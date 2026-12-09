#include <gtest/gtest.h>

#include <cstring>

#include "BluetoothDeviceList.h"

using BluetoothDeviceList::Device;
using BluetoothDeviceList::List;

namespace {

List parse(const char* json, bool* ok = nullptr) {
  JsonDocument doc;
  EXPECT_FALSE(deserializeJson(doc, json));
  List list;
  const bool parsed = BluetoothDeviceList::fromJson(doc.as<JsonVariantConst>(), list);
  if (ok) *ok = parsed;
  return list;
}

Device device(const char* addr, const char* name, uint8_t addrType) {
  Device d;
  strcpy(d.addr, addr);
  strcpy(d.name, name);
  d.addrType = addrType;
  return d;
}

}  // namespace

TEST(BluetoothDeviceList, RoundTrip) {
  List list;
  list.devices[0] = device("AA:BB:CC:DD:EE:01", "Remote", 1);
  list.devices[1] = device("AA:BB:CC:DD:EE:02", "", 0);
  list.count = 2;
  JsonDocument doc;
  BluetoothDeviceList::toJson(list, doc);
  List back;
  ASSERT_TRUE(BluetoothDeviceList::fromJson(doc.as<JsonVariantConst>(), back));
  ASSERT_TRUE(BluetoothDeviceList::sameAddresses(list, back));
  EXPECT_STREQ(back.devices[0].name, "Remote");
  EXPECT_STREQ(back.devices[1].name, "");
}

TEST(BluetoothDeviceList, EmptyListIsWrittenAsEmptyArray) {
  JsonDocument doc;
  BluetoothDeviceList::toJson(List{}, doc);
  std::string out;
  serializeJson(doc, out);
  EXPECT_EQ(out, R"({"devices":[]})");
}

TEST(BluetoothDeviceList, MissingArrayIsRejected) {
  bool ok = true;
  parse(R"({"other":1})", &ok);
  EXPECT_FALSE(ok);
}

TEST(BluetoothDeviceList, InvalidEntriesAreSkipped) {
  const List list = parse(R"({"devices":[
    {"addr":"AA:BB:CC:DD:EE:0","name":"short","addrType":0},
    {"addr":"AA-BB-CC-DD-EE-01","name":"dashes","addrType":0},
    {"addr":"AA:BB:CC:DD:EE:0G","name":"not hex","addrType":0},
    {"addr":"AA:BB:CC:DD:EE:01","name":"no type"},
    {"addr":"AA:BB:CC:DD:EE:02","name":"bad type","addrType":4},
    {"addr":"AA:BB:CC:DD:EE:03","name":"ok","addrType":1},
    {"addr":"aa:bb:cc:dd:ee:03","name":"duplicate","addrType":0}
  ]})");
  ASSERT_EQ(list.count, 1);
  EXPECT_STREQ(list.devices[0].name, "ok");
}

TEST(BluetoothDeviceList, AtMostFourDevices) {
  const List list = parse(R"({"devices":[
    {"addr":"AA:BB:CC:DD:EE:01","name":"1","addrType":0},
    {"addr":"AA:BB:CC:DD:EE:02","name":"2","addrType":0},
    {"addr":"AA:BB:CC:DD:EE:03","name":"3","addrType":0},
    {"addr":"AA:BB:CC:DD:EE:04","name":"4","addrType":0},
    {"addr":"AA:BB:CC:DD:EE:05","name":"5","addrType":0}
  ]})");
  ASSERT_EQ(list.count, 4);
  EXPECT_STREQ(list.devices[3].name, "4");
}

TEST(BluetoothDeviceList, LongNameIsCutAtCharacterBoundary) {
  // 10 three-byte Hangul syllables: 30 bytes fit, the 11th would not.
  const List list = parse(R"({"devices":[{"addr":"AA:BB:CC:DD:EE:01","name":"가나다라마바사아자차카","addrType":0}]})");
  ASSERT_EQ(list.count, 1);
  EXPECT_STREQ(list.devices[0].name, "가나다라마바사아자차");
}

TEST(BluetoothDeviceList, AddMissingKeepsOrderAndLimit) {
  List into;
  into.devices[0] = device("AA:BB:CC:DD:EE:01", "a", 0);
  into.devices[1] = device("AA:BB:CC:DD:EE:02", "b", 0);
  into.devices[2] = device("AA:BB:CC:DD:EE:03", "c", 0);
  into.count = 3;
  List from;
  from.devices[0] = device("aa:bb:cc:dd:ee:02", "b again", 0);
  from.devices[1] = device("AA:BB:CC:DD:EE:04", "d", 1);
  from.devices[2] = device("AA:BB:CC:DD:EE:05", "e", 0);
  from.count = 3;
  EXPECT_TRUE(BluetoothDeviceList::addMissing(into, from));
  ASSERT_EQ(into.count, 4);
  EXPECT_STREQ(into.devices[1].name, "b");
  EXPECT_STREQ(into.devices[3].name, "d");
  EXPECT_FALSE(BluetoothDeviceList::addMissing(into, from));
}

TEST(BluetoothDeviceList, SameAddressesIgnoresNamesAndCase) {
  List a;
  a.devices[0] = device("AA:BB:CC:DD:EE:01", "a", 0);
  a.devices[1] = device("AA:BB:CC:DD:EE:02", "b", 1);
  a.count = 2;
  List b = a;
  strcpy(b.devices[0].name, "renamed");
  strcpy(b.devices[1].addr, "aa:bb:cc:dd:ee:02");
  EXPECT_TRUE(BluetoothDeviceList::sameAddresses(a, b));
  b.devices[1].addrType = 0;
  EXPECT_FALSE(BluetoothDeviceList::sameAddresses(a, b));
}

TEST(BluetoothDeviceList, SameAddressesComparesOrderAndCount) {
  List a;
  a.devices[0] = device("AA:BB:CC:DD:EE:01", "a", 0);
  a.devices[1] = device("AA:BB:CC:DD:EE:02", "b", 0);
  a.count = 2;
  List b = a;
  b.devices[0] = a.devices[1];
  b.devices[1] = a.devices[0];
  EXPECT_FALSE(BluetoothDeviceList::sameAddresses(a, b));
  b = a;
  b.count = 1;
  EXPECT_FALSE(BluetoothDeviceList::sameAddresses(a, b));
}
