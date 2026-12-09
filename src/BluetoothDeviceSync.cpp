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
// Set once the pairings made before the shared file existed have been merged into it.
constexpr const char* APP_NAMESPACE = "cp-bt";
constexpr const char* MERGED_KEY = "merged";

// The SDK's blob is read and written as Device records, so the two layouts must match.
using SdkPairing = freeink::PairedHidDevice;
static_assert(freeink::BleKeyboardHost::kMaxBonds == MAX_DEVICES);
static_assert(sizeof(SdkPairing) == sizeof(Device));
static_assert(offsetof(SdkPairing, addr) == offsetof(Device, addr) && sizeof(SdkPairing::addr) == sizeof(Device::addr));
static_assert(offsetof(SdkPairing, name) == offsetof(Device, name) && sizeof(SdkPairing::name) == sizeof(Device::name));
static_assert(offsetof(SdkPairing, addrType) == offsetof(Device, addrType));

enum class FileState : uint8_t { Missing, Loaded, Unreadable };

// False when the SDK's record cannot be read whole; `list` is then empty.
bool readPairings(List& list) {
  list.count = 0;
  Preferences prefs;
  // The namespace exists only once the SDK has stored a pairing.
  if (!prefs.begin(SDK_NAMESPACE, true)) return true;
  uint8_t count = prefs.getUChar("n", 0);
  if (count > MAX_DEVICES) count = MAX_DEVICES;
  const size_t bytes = count * sizeof(Device);
  const bool whole = count == 0 || prefs.getBytes("b", list.devices, bytes) == bytes;
  prefs.end();
  if (!whole) return false;
  for (uint8_t i = 0; i < count; i++) {
    list.devices[i].addr[sizeof(Device::addr) - 1] = '\0';
    list.devices[i].name[sizeof(Device::name) - 1] = '\0';
  }
  list.count = count;
  return true;
}

bool writePairings(const List& list) {
  Preferences prefs;
  if (!prefs.begin(SDK_NAMESPACE, false)) return false;
  bool ok = prefs.putUChar("n", list.count) == 1;
  if (ok && list.count > 0) {
    const size_t bytes = list.count * sizeof(Device);
    ok = prefs.putBytes("b", list.devices, bytes) == bytes;
  }
  prefs.end();
  return ok;
}

FileState readFile(List& list) {
  // exists() is also false without a card; then nothing is known about the file.
  if (!Storage.exists(FILE_PATH)) return Storage.ready() ? FileState::Missing : FileState::Unreadable;
  JsonDocument doc;
  if (!PersistableStoreBase::readDocFromFile(FILE_PATH, doc) || !fromJson(doc.as<JsonVariantConst>(), list)) {
    return FileState::Unreadable;
  }
  return FileState::Loaded;
}

// Logs on failure.
bool writeFile(const List& list) {
  JsonDocument doc;
  toJson(list, doc);
  return PersistableStoreBase::writeDocToFile(FILE_PATH, doc);
}

bool mergedBefore() {
  Preferences prefs;
  if (!prefs.begin(APP_NAMESPACE, true)) return false;
  const bool merged = prefs.getBool(MERGED_KEY, false);
  prefs.end();
  return merged;
}

void markMerged() {
  Preferences prefs;
  if (!prefs.begin(APP_NAMESPACE, false)) return;
  prefs.putBool(MERGED_KEY, true);
  prefs.end();
}

}  // namespace

bool syncAtBoot() {
  List pairings;
  if (!readPairings(pairings)) LOG_ERR("BT", "Stored pairings unreadable; %s decides", FILE_PATH);
  List file;
  const FileState state = readFile(file);
  if (state == FileState::Unreadable) {
    LOG_ERR("BT", "%s unreadable; pairings left as they are", FILE_PATH);
    return false;
  }
  if (!mergedBefore()) {
    // The file's devices come first; ours fill the remaining slots.
    const bool added = addMissing(file, pairings);
    if ((added || state == FileState::Missing) && !writeFile(file)) return false;
    markMerged();
  } else if (state == FileState::Missing) {
    writeFile(pairings);
    return false;
  }
  if (sameAddresses(file, pairings)) return false;
  if (!writePairings(file)) {
    LOG_ERR("BT", "Failed to store pairings from %s", FILE_PATH);
    return false;
  }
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
