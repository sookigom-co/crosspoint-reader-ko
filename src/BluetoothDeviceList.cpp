#include "BluetoothDeviceList.h"

#include <cctype>
#include <cstring>

namespace BluetoothDeviceList {

namespace {

constexpr uint8_t MAX_ADDR_TYPE = 3;

// "AA:BB:CC:DD:EE:FF", hex digits in either case.
bool validAddress(const char* addr) {
  if (strlen(addr) != sizeof(Device::addr) - 1) return false;
  for (size_t i = 0; i < sizeof(Device::addr) - 1; i++) {
    const bool colon = i % 3 == 2;
    if (colon ? addr[i] != ':' : !isxdigit(static_cast<unsigned char>(addr[i]))) return false;
  }
  return true;
}

// Copies at most outSize - 1 bytes without cutting a UTF-8 sequence.
void copyUtf8(char* out, const size_t outSize, const char* value) {
  size_t len = strnlen(value, outSize);
  if (len >= outSize) {
    len = outSize - 1;
    while (len > 0 && (static_cast<unsigned char>(value[len]) & 0xC0) == 0x80) len--;
  }
  memcpy(out, value, len);
  out[len] = '\0';
}

}  // namespace

void toJson(const List& list, JsonDocument& doc) {
  JsonArray devices = doc["devices"].to<JsonArray>();
  for (uint8_t i = 0; i < list.count && i < MAX_DEVICES; i++) {
    JsonObject d = devices.add<JsonObject>();
    d["addr"] = list.devices[i].addr;
    d["name"] = list.devices[i].name;
    d["addrType"] = list.devices[i].addrType;
  }
}

bool fromJson(JsonVariantConst doc, List& list) {
  list.count = 0;
  if (!doc["devices"].is<JsonArrayConst>()) return false;
  for (const JsonObjectConst d : doc["devices"].as<JsonArrayConst>()) {
    if (list.count >= MAX_DEVICES) break;
    const char* addr = d["addr"] | "";
    if (!validAddress(addr) || indexOf(list, addr) >= 0) continue;
    if (!d["addrType"].is<uint8_t>() || d["addrType"].as<uint8_t>() > MAX_ADDR_TYPE) continue;
    Device& out = list.devices[list.count++];
    copyUtf8(out.addr, sizeof(out.addr), addr);
    copyUtf8(out.name, sizeof(out.name), d["name"] | "");
    out.addrType = d["addrType"].as<uint8_t>();
  }
  return true;
}

int indexOf(const List& list, const char* addr) {
  for (uint8_t i = 0; i < list.count; i++) {
    if (strcasecmp(list.devices[i].addr, addr) == 0) return i;
  }
  return -1;
}

bool sameAddresses(const List& a, const List& b) {
  if (a.count != b.count) return false;
  for (uint8_t i = 0; i < a.count; i++) {
    const Device& x = a.devices[i];
    const Device& y = b.devices[i];
    if (strcasecmp(x.addr, y.addr) != 0 || x.addrType != y.addrType) return false;
  }
  return true;
}

bool addMissing(List& into, const List& from) {
  bool added = false;
  for (uint8_t i = 0; i < from.count && into.count < MAX_DEVICES; i++) {
    if (indexOf(into, from.devices[i].addr) >= 0) continue;
    into.devices[into.count++] = from.devices[i];
    added = true;
  }
  return added;
}

}  // namespace BluetoothDeviceList
