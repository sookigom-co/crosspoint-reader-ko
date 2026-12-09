#pragma once

#include <ArduinoJson.h>

#include <cstdint>

// Paired Bluetooth devices shared with the MicroSlate dual-boot app (docs/file-formats.md).
namespace BluetoothDeviceList {

constexpr const char* FILE_PATH = "/.config/bluetooth.json";
// The SDK keeps at most this many pairings (BleKeyboardHost::kMaxBonds).
constexpr uint8_t MAX_DEVICES = 4;

struct Device {
  char addr[18] = "";
  char name[32] = "";
  uint8_t addrType = 0;
};

struct List {
  Device devices[MAX_DEVICES];
  uint8_t count = 0;
};

void toJson(const List& list, JsonDocument& doc);
// False when the document has no "devices" array; invalid and duplicate entries are skipped.
bool fromJson(JsonVariantConst doc, List& list);
int indexOf(const List& list, const char* addr);
// Same addresses and address types in the same order; names are not compared.
bool sameAddresses(const List& a, const List& b);
// Appends the devices of `from` that `into` lacks while there is room; true when any was added.
bool addMissing(List& into, const List& from);

// Before the radio starts: takes the file's devices when the other app changed them; true when replaced.
bool syncAtBoot();
// Writes the page turner's stored pairings to the file; logs when either cannot be read or written.
void save();
// Whether the page turner's stored pairings include `addr`; false when they cannot be read.
bool isPaired(const char* addr);

}  // namespace BluetoothDeviceList
