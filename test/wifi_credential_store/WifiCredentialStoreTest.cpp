#include <CredentialIntegrity.h>
#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

#include "WifiCredentialStore.h"

namespace {

constexpr const char* HANGUL = "\xEA\xB0\x80";  // U+AC00, 3 UTF-8 bytes

std::string repeat(const std::string& unit, const size_t count) {
  std::string out;
  for (size_t i = 0; i < count; ++i) out += unit;
  return out;
}

void addEntry(JsonArray arr, const std::string& ssid, const std::string& password) {
  JsonObject obj = arr.add<JsonObject>();
  obj["ssid"] = ssid;
  obj["password_obf"] = password;
  obj["password_len"] = password.size();
  obj["password_crc32"] = credential_integrity::crc32(password);
}

class WifiCredentialStoreTest : public ::testing::Test {
 protected:
  void SetUp() override { load({}); }

  void load(const std::vector<std::pair<std::string, std::string>>& entries) {
    JsonDocument doc;
    JsonArray arr = doc["credentials"].to<JsonArray>();
    for (const auto& [ssid, password] : entries) addEntry(arr, ssid, password);
    store.resaveRequested = false;
    store.fromJson(doc.as<JsonVariantConst>());
    store.saveCount = 0;
    store.savedJson.clear();
  }

  WifiCredentialStore& store = WifiCredentialStore::getInstance();
};

TEST(WifiCredentialLimits, SsidBoundariesAreBytes) {
  EXPECT_FALSE(WifiCredentialStore::isValidSsid(""));
  EXPECT_TRUE(WifiCredentialStore::isValidSsid("a"));
  EXPECT_TRUE(WifiCredentialStore::isValidSsid(std::string(32, 'a')));
  EXPECT_FALSE(WifiCredentialStore::isValidSsid(std::string(33, 'a')));
  EXPECT_TRUE(WifiCredentialStore::isValidSsid(repeat(HANGUL, 10) + "ab"));    // 12 chars, 32 bytes
  EXPECT_FALSE(WifiCredentialStore::isValidSsid(repeat(HANGUL, 10) + "abc"));  // 13 chars, 33 bytes
  EXPECT_FALSE(WifiCredentialStore::isValidSsid(repeat(HANGUL, 11)));          // 11 chars, 33 bytes
}

TEST(WifiCredentialLimits, PasswordBoundariesAreBytes) {
  EXPECT_TRUE(WifiCredentialStore::isValidPassword(""));
  EXPECT_TRUE(WifiCredentialStore::isValidPassword(std::string(64, 'p')));
  EXPECT_FALSE(WifiCredentialStore::isValidPassword(std::string(65, 'p')));
  EXPECT_TRUE(WifiCredentialStore::isValidPassword(repeat(HANGUL, 21) + "p"));  // 64 bytes
  EXPECT_FALSE(WifiCredentialStore::isValidPassword(repeat(HANGUL, 22)));       // 66 bytes
}

TEST_F(WifiCredentialStoreTest, AddAcceptsValuesAtTheLimits) {
  const std::string ssid(32, 's');
  const std::string password(64, 'p');
  EXPECT_TRUE(store.addCredential(ssid, password));
  EXPECT_EQ(store.saveCount, 1);
  const auto saved = store.findCredential(ssid);
  ASSERT_TRUE(saved.has_value());
  EXPECT_EQ(saved->password, password);
}

TEST_F(WifiCredentialStoreTest, AddRejectsOversizedValuesWithoutChangingTheList) {
  load({{"Home", "secret"}});

  EXPECT_FALSE(store.addCredential(std::string(33, 's'), "secret"));
  EXPECT_FALSE(store.addCredential(repeat(HANGUL, 11), "secret"));
  EXPECT_FALSE(store.addCredential("", "secret"));
  EXPECT_FALSE(store.addCredential("Office", std::string(65, 'p')));
  EXPECT_FALSE(store.addCredential("Home", std::string(65, 'p')));  // existing entry kept as is

  EXPECT_EQ(store.saveCount, 0);
  EXPECT_EQ(store.getCredentialCount(), 1u);
  const auto home = store.findCredential("Home");
  ASSERT_TRUE(home.has_value());
  EXPECT_EQ(home->password, "secret");
}

TEST_F(WifiCredentialStoreTest, LoadDropsOversizedSsidAndRequestsResave) {
  load({{"Home", "secret"}, {std::string(33, 's'), "x"}, {repeat(HANGUL, 11), "y"}, {std::string(32, 'k'), "z"}});

  EXPECT_TRUE(store.resaveRequested);
  EXPECT_EQ(store.getCredentialCount(), 2u);
  EXPECT_TRUE(store.hasSavedCredential("Home"));
  EXPECT_TRUE(store.hasSavedCredential(std::string(32, 'k')));
}

TEST_F(WifiCredentialStoreTest, LoadKeepsValidFileWithoutResave) {
  load({{std::string(32, 's'), std::string(64, 'p')}, {"Open", ""}});

  EXPECT_FALSE(store.resaveRequested);
  EXPECT_EQ(store.getCredentialCount(), 2u);
}

}  // namespace
