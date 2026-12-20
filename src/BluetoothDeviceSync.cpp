#include "BluetoothDeviceList.h"

#if defined(FREEINK_CAP_BLE_HID_HOST) && FREEINK_CAP_BLE_HID_HOST

#include <BleKeyboardHost.h>
#include <HalStorage.h>
#include <Logging.h>
#include <PersistableStore.h>
#include <Preferences.h>

#include <cstddef>

namespace BluetoothDeviceList {

namespace {

// The SDK's record of its pairings, read by BleKeyboardHost::begin() (loadBonds/persistBonds).
constexpr const char* SDK_NAMESPACE = "freeink-hid";

// The SDK's blob is read and written as Device records, so the two layouts must match.
using SdkPairing = freeink::PairedHidDevice;
static_assert(freeink::BleKeyboardHost::kMaxBonds == MAX_DEVICES);
static_assert(sizeof(SdkPairing) == sizeof(Device));
static_assert(offsetof(SdkPairing, addr) == offsetof(Device, addr) && sizeof(SdkPairing::addr) == sizeof(Device::addr));
static_assert(offsetof(SdkPairing, name) == offsetof(Device, name) && sizeof(SdkPairing::name) == sizeof(Device::name));
static_assert(offsetof(SdkPairing, addrType) == offsetof(Device, addrType));

// The last file list known to match the stored pairings, in the SDK's blob layout.
constexpr const char* SYNCED_NAMESPACE = "cp-bt-file";

enum class ReadState : uint8_t { Missing, Loaded, Unreadable };

// `list` is empty unless Loaded.
ReadState readStored(const char* ns, List& list) {
  list.count = 0;
  Preferences prefs;
  if (!prefs.begin(ns, true)) return ReadState::Missing;
  if (!prefs.isKey("n")) {
    prefs.end();
    return ReadState::Missing;
  }
  uint8_t count = prefs.getUChar("n", 0);
  if (count > MAX_DEVICES) count = MAX_DEVICES;
  const size_t bytes = count * sizeof(Device);
  const bool whole = count == 0 || prefs.getBytes("b", list.devices, bytes) == bytes;
  prefs.end();
  if (!whole) return ReadState::Unreadable;
  for (uint8_t i = 0; i < count; i++) {
    list.devices[i].addr[sizeof(Device::addr) - 1] = '\0';
    list.devices[i].name[sizeof(Device::name) - 1] = '\0';
  }
  list.count = count;
  return ReadState::Loaded;
}

bool writeStored(const char* ns, const List& list) {
  Preferences prefs;
  if (!prefs.begin(ns, false)) return false;
  // Zero "n" first so a power cut between commits leaves an empty list, not a count/blob size mismatch.
  bool ok = prefs.putUChar("n", 0) == 1;
  if (ok && list.count > 0) {
    const size_t bytes = list.count * sizeof(Device);
    ok = prefs.putBytes("b", list.devices, bytes) == bytes && prefs.putUChar("n", list.count) == 1;
  }
  prefs.end();
  return ok;
}

// False when the SDK's record cannot be read whole; no record yet reads as empty.
bool readPairings(List& list) { return readStored(SDK_NAMESPACE, list) != ReadState::Unreadable; }

bool writePairings(const List& list) { return writeStored(SDK_NAMESPACE, list); }

void rememberSynced(const List& list) {
  if (writeStored(SYNCED_NAMESPACE, list)) return;
  LOG_ERR("BT", "Failed to record the list synced with %s", FILE_PATH);
  // A stale record would make a later change by the other app look like this app's missed save.
  Preferences prefs;
  if (prefs.begin(SYNCED_NAMESPACE, false)) {
    prefs.remove("n");
    prefs.end();
  }
}

ReadState readFile(List& list) {
  // exists() is also false without a card; then nothing is known about the file.
  if (!Storage.exists(FILE_PATH)) return Storage.ready() ? ReadState::Missing : ReadState::Unreadable;
  JsonDocument doc;
  if (!PersistableStoreBase::readDocFromFile(FILE_PATH, doc) || !fromJson(doc.as<JsonVariantConst>(), list)) {
    return ReadState::Unreadable;
  }
  return ReadState::Loaded;
}

// Logs on failure.
bool writeFile(const List& list) {
  JsonDocument doc;
  toJson(list, doc);
  if (!PersistableStoreBase::writeDocToFile(FILE_PATH, doc)) return false;
  rememberSynced(list);
  return true;
}

}  // namespace

bool syncAtBoot() {
  List pairings;
  const bool pairingsRead = readPairings(pairings);
  if (!pairingsRead) LOG_ERR("BT", "Stored pairings unreadable; %s decides", FILE_PATH);
  List file;
  const ReadState state = readFile(file);
  if (state == ReadState::Unreadable) {
    LOG_ERR("BT", "%s unreadable; pairings left as they are", FILE_PATH);
    return false;
  }
  if (state == ReadState::Missing) {
    // An empty list from a failed read would make the next boot forget every pairing.
    if (pairingsRead) writeFile(pairings);
    return false;
  }
  List synced;
  const bool syncedKnown = readStored(SYNCED_NAMESPACE, synced) == ReadState::Loaded;
  if (sameAddresses(file, pairings)) {
    if (!syncedKnown || !sameAddresses(file, synced)) rememberSynced(file);
    return false;
  }
  // The other app left the file as it was, so this app's later save failed.
  if (pairingsRead && syncedKnown && sameAddresses(file, synced)) {
    LOG_INF("BT", "%s missed a save; rewriting it from the stored pairings", FILE_PATH);
    writeFile(pairings);
    return false;
  }
  if (!writePairings(file)) {
    LOG_ERR("BT", "Failed to store pairings from %s", FILE_PATH);
    return false;
  }
  rememberSynced(file);
  LOG_INF("BT", "Pairings taken from %s (%u devices)", FILE_PATH, file.count);
  return true;
}

void save() {
  List pairings;
  if (!readPairings(pairings)) {
    LOG_ERR("BT", "Stored pairings unreadable; %s left as it is", FILE_PATH);
    return;
  }
  writeFile(pairings);
}

bool isPaired(const char* addr) {
  List pairings;
  return readPairings(pairings) && indexOf(pairings, addr) >= 0;
}

}  // namespace BluetoothDeviceList

#else

namespace BluetoothDeviceList {

bool syncAtBoot() { return false; }
void save() {}
bool isPaired(const char*) { return false; }

}  // namespace BluetoothDeviceList

#endif
