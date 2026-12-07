#include <gtest/gtest.h>

#include <string>

#include "HalStorage.h"
#include "LegacyConfigPath.h"
#include "WifiCredentialStore.h"
#include "util/ConfigDirMigration.h"

namespace {

class ConfigDirMigrationTest : public ::testing::Test {
 protected:
  void SetUp() override {
    fake::reset();
    WIFI_STORE.reset();
  }
};

void addLegacyCard(const bool withWifi) {
  fake::addDir("/.crosspoint");
  fake::addFile("/.crosspoint/settings.json");
  fake::addDir("/.crosspoint/epub_1");
  fake::addFile("/.crosspoint/epub_1/progress.bin");
  if (withWifi) fake::addFile("/.crosspoint/wifi.json");
}

bool renamedWifiFile() {
  for (const auto& entry : fake::renames) {
    if (entry.find("wifi.json") != std::string::npos) return true;
  }
  return false;
}

}  // namespace

TEST_F(ConfigDirMigrationTest, FreshCardIsLeftAlone) {
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_TRUE(fake::entries.empty());
  EXPECT_TRUE(fake::renames.empty());
  EXPECT_EQ(WIFI_STORE.loads, 0);
}

TEST_F(ConfigDirMigrationTest, MovesFolderAndLiftsWifiFile) {
  addLegacyCard(true);
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_FALSE(Storage.exists("/.crosspoint"));
  EXPECT_TRUE(Storage.exists("/.config"));
  EXPECT_TRUE(Storage.exists("/.config/crosspoint/settings.json"));
  EXPECT_TRUE(Storage.exists("/.config/crosspoint/epub_1/progress.bin"));
  EXPECT_TRUE(Storage.exists("/.config/wifi.json"));
  EXPECT_FALSE(Storage.exists("/.config/crosspoint/wifi.json"));
  ASSERT_EQ(WIFI_STORE.imports.size(), 1u);
  EXPECT_EQ(WIFI_STORE.imports[0], "/.config/crosspoint/wifi.json");
  EXPECT_EQ(WIFI_STORE.loads, 0);
}

TEST_F(ConfigDirMigrationTest, WifiFileIsNeverRenamed) {
  addLegacyCard(true);
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_FALSE(renamedWifiFile());
  EXPECT_EQ(fake::renames.size(), 1u);
}

TEST_F(ConfigDirMigrationTest, MovesFolderWithoutWifiFile) {
  addLegacyCard(false);
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_TRUE(Storage.exists("/.config/crosspoint/settings.json"));
  EXPECT_FALSE(Storage.exists("/.config/wifi.json"));
  EXPECT_TRUE(WIFI_STORE.imports.empty());
}

TEST_F(ConfigDirMigrationTest, ReusesConfigRootCreatedByOtherApp) {
  fake::addDir("/.config");
  fake::addDir("/.config/microslate");
  fake::addFile("/.config/microslate/ui_prefs.json");
  addLegacyCard(true);
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_TRUE(Storage.exists("/.config/crosspoint/settings.json"));
  EXPECT_TRUE(Storage.exists("/.config/microslate/ui_prefs.json"));
  EXPECT_TRUE(Storage.exists("/.config/wifi.json"));
  EXPECT_FALSE(Storage.exists("/.crosspoint"));
}

TEST_F(ConfigDirMigrationTest, MergesIntoSharedWifiFileCreatedByOtherApp) {
  fake::addDir("/.config");
  fake::addFile("/.config/wifi.json");
  addLegacyCard(true);
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_EQ(WIFI_STORE.loads, 1);
  ASSERT_EQ(WIFI_STORE.imports.size(), 1u);
  EXPECT_EQ(WIFI_STORE.imports[0], "/.config/crosspoint/wifi.json");
  EXPECT_FALSE(Storage.exists("/.config/crosspoint/wifi.json"));
  EXPECT_TRUE(Storage.exists("/.config/wifi.json"));
  EXPECT_TRUE(Storage.exists("/.config/crosspoint/settings.json"));
}

TEST_F(ConfigDirMigrationTest, UnreadableSharedWifiFileIsNotReplaced) {
  fake::addDir("/.config");
  fake::addFile("/.config/wifi.json");
  addLegacyCard(true);
  WIFI_STORE.loadResult = false;
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_EQ(WIFI_STORE.loads, 1);
  EXPECT_TRUE(WIFI_STORE.imports.empty());
  EXPECT_TRUE(Storage.exists("/.config/crosspoint/wifi.json"));
  EXPECT_TRUE(Storage.exists("/.config/wifi.json"));
}

TEST_F(ConfigDirMigrationTest, ZeroByteSharedWifiFileIsReplaced) {
  fake::addDir("/.config");
  fake::addFile("/.config/wifi.json", 0);
  addLegacyCard(true);
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_EQ(WIFI_STORE.loads, 0);
  ASSERT_EQ(WIFI_STORE.imports.size(), 1u);
  EXPECT_FALSE(Storage.exists("/.config/crosspoint/wifi.json"));
  EXPECT_EQ(fake::entries.at("/.config/wifi.json").bytes, 1u);
}

TEST_F(ConfigDirMigrationTest, ZeroByteLegacyWifiFileIsDiscarded) {
  fake::addDir("/.config");
  fake::addDir("/.config/crosspoint");
  fake::addFile("/.config/crosspoint/wifi.json", 0);
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_FALSE(Storage.exists("/.config/crosspoint/wifi.json"));
  EXPECT_FALSE(Storage.exists("/.config/wifi.json"));
  EXPECT_TRUE(WIFI_STORE.imports.empty());
  EXPECT_EQ(WIFI_STORE.loads, 0);
}

TEST_F(ConfigDirMigrationTest, FailedImportKeepsOurWifiFile) {
  fake::addDir("/.config");
  fake::addFile("/.config/wifi.json");
  addLegacyCard(true);
  WIFI_STORE.importResult = false;
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_TRUE(Storage.exists("/.config/crosspoint/wifi.json"));
  EXPECT_TRUE(Storage.exists("/.config/wifi.json"));
}

TEST_F(ConfigDirMigrationTest, LeavesOldFolderWhenNewOneHasContent) {
  fake::addDir("/.config");
  fake::addDir("/.config/crosspoint");
  fake::addFile("/.config/crosspoint/settings.json");
  addLegacyCard(true);
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_TRUE(Storage.exists("/.crosspoint/settings.json"));
  EXPECT_TRUE(Storage.exists("/.crosspoint/wifi.json"));
  EXPECT_TRUE(Storage.exists("/.config/crosspoint/settings.json"));
  EXPECT_FALSE(Storage.exists("/.config/wifi.json"));
  EXPECT_TRUE(fake::renames.empty());
  EXPECT_TRUE(WIFI_STORE.imports.empty());
}

TEST_F(ConfigDirMigrationTest, EmptyFolderLeftByInterruptedMoveIsReplaced) {
  fake::addDir("/.config");
  fake::addDir("/.config/crosspoint");
  addLegacyCard(true);
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_FALSE(Storage.exists("/.crosspoint"));
  EXPECT_TRUE(Storage.exists("/.config/crosspoint/settings.json"));
  EXPECT_TRUE(Storage.exists("/.config/wifi.json"));
}

TEST_F(ConfigDirMigrationTest, ZeroByteFileLeftByInterruptedMoveIsReplaced) {
  fake::addDir("/.config");
  fake::addFile("/.config/crosspoint", 0);
  addLegacyCard(false);
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_FALSE(Storage.exists("/.crosspoint"));
  EXPECT_TRUE(Storage.exists("/.config/crosspoint/settings.json"));
}

TEST_F(ConfigDirMigrationTest, FileWithContentAtNewPathIsKept) {
  fake::addDir("/.config");
  fake::addFile("/.config/crosspoint", 12);
  addLegacyCard(false);
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_TRUE(Storage.exists("/.crosspoint/settings.json"));
  EXPECT_TRUE(fake::renames.empty());
}

TEST_F(ConfigDirMigrationTest, RetryClearsTheEmptyFolderLeftByTheFirstAttempt) {
  fake::failRenameOnceLeavingStub = true;
  addLegacyCard(true);
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_EQ(fake::renames.size(), 2u);
  EXPECT_FALSE(Storage.exists("/.crosspoint"));
  EXPECT_TRUE(Storage.exists("/.config/crosspoint/settings.json"));
  EXPECT_TRUE(Storage.exists("/.config/wifi.json"));
}

TEST_F(ConfigDirMigrationTest, FailedMoveIsRetriedOnceAndLeavesOldFolderIntact) {
  fake::failRename = true;
  addLegacyCard(true);
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_EQ(fake::renames.size(), 2u);
  EXPECT_TRUE(Storage.exists("/.crosspoint/settings.json"));
  EXPECT_TRUE(Storage.exists("/.crosspoint/wifi.json"));
  EXPECT_FALSE(Storage.exists("/.config/crosspoint"));
  EXPECT_FALSE(Storage.exists("/.config/wifi.json"));
  EXPECT_TRUE(WIFI_STORE.imports.empty());
}

TEST_F(ConfigDirMigrationTest, MigratedCardIsANoOp) {
  fake::addDir("/.config");
  fake::addDir("/.config/crosspoint");
  fake::addFile("/.config/crosspoint/settings.json");
  fake::addFile("/.config/wifi.json");
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_TRUE(fake::renames.empty());
  EXPECT_TRUE(WIFI_STORE.imports.empty());
  EXPECT_EQ(WIFI_STORE.loads, 0);
}

TEST_F(ConfigDirMigrationTest, LiftsWifiFileLeftBehindByAnEarlierBoot) {
  fake::addDir("/.config");
  fake::addDir("/.config/crosspoint");
  fake::addFile("/.config/crosspoint/wifi.json");
  ConfigDirMigration::migrateLegacyLayout();
  EXPECT_TRUE(Storage.exists("/.config/wifi.json"));
  EXPECT_FALSE(Storage.exists("/.config/crosspoint/wifi.json"));
  ASSERT_EQ(WIFI_STORE.imports.size(), 1u);
  EXPECT_FALSE(renamedWifiFile());
}

TEST(LegacyConfigPath, RewritesOnlyTheOldPrefix) {
  std::string path = "/.crosspoint/epub_42/thumb_[HEIGHT].bmp";
  EXPECT_TRUE(legacy_config_path::rewrite(path));
  EXPECT_EQ(path, "/.config/crosspoint/epub_42/thumb_[HEIGHT].bmp");
  EXPECT_FALSE(legacy_config_path::rewrite(path));

  std::string other = "/fonts/Family/Family_14.epdfont";
  EXPECT_FALSE(legacy_config_path::rewrite(other));
  EXPECT_EQ(other, "/fonts/Family/Family_14.epdfont");

  std::string empty;
  EXPECT_FALSE(legacy_config_path::rewrite(empty));
  std::string folderOnly = "/.crosspoint";
  EXPECT_FALSE(legacy_config_path::rewrite(folderOnly));
}

TEST(LegacyConfigPath, RewritesFixedBufferWhenTheLongerPrefixFits) {
  char path[64] = "/.crosspoint/fonts/KoPub_14.epdfont";
  EXPECT_TRUE(legacy_config_path::rewrite(path, sizeof(path)));
  EXPECT_STREQ(path, "/.config/crosspoint/fonts/KoPub_14.epdfont");

  char untouched[64] = "/.fonts/KoPub_14.epdfont";
  EXPECT_FALSE(legacy_config_path::rewrite(untouched, sizeof(untouched)));
  EXPECT_STREQ(untouched, "/.fonts/KoPub_14.epdfont");
}

TEST(LegacyConfigPath, ClearsFixedBufferWhenTheLongerPrefixDoesNotFit) {
  // 13 + 50 = 63 chars fit the old prefix; 20 + 50 = 70 do not fit 64 bytes.
  char path[64] = "/.crosspoint/fonts/01234567890123456789012345678901234567890.ep";
  ASSERT_EQ(strlen(path), 63u);
  EXPECT_TRUE(legacy_config_path::rewrite(path, sizeof(path)));
  EXPECT_STREQ(path, "");
}

TEST(LegacyConfigPath, DirNamesMatchThePrefixes) {
  EXPECT_EQ(std::string(legacy_config_path::OLD_DIR) + "/", legacy_config_path::OLD_PREFIX);
  EXPECT_EQ(std::string(legacy_config_path::NEW_DIR) + "/", legacy_config_path::NEW_PREFIX);
}
