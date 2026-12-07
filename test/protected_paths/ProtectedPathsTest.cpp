#include <gtest/gtest.h>

#include "network/ProtectedPaths.h"

using protectedpaths::isPluginPath;
using protectedpaths::isSensitivePath;

TEST(ProtectedPaths, CredentialStoresAreSensitive) {
  EXPECT_TRUE(isSensitivePath("/.config/wifi.json"));
  EXPECT_TRUE(isSensitivePath("/.config/crosspoint/opds.json"));
  EXPECT_TRUE(isSensitivePath("/.config/crosspoint/koreader.json"));
  EXPECT_TRUE(isSensitivePath("/.config/wifi.json.tmp"));
  EXPECT_TRUE(isSensitivePath("/.Config/CrossPoint/OPDS.json"));
}

TEST(ProtectedPaths, OldLocationsStaySensitive) {
  EXPECT_TRUE(isSensitivePath("/.crosspoint/wifi.json"));
  EXPECT_TRUE(isSensitivePath("/.crosspoint/opds.json"));
  EXPECT_TRUE(isSensitivePath("/.crosspoint/koreader.json"));
  EXPECT_TRUE(isSensitivePath("/.config/crosspoint/wifi.json"));
}

TEST(ProtectedPaths, SpellingVariantsCannotDodgeTheMatch) {
  EXPECT_TRUE(isSensitivePath("/.config/./wifi.json"));
  EXPECT_TRUE(isSensitivePath("//.config//crosspoint//opds.json"));
  EXPECT_TRUE(isSensitivePath("/.config/crosspoint/plugins/../koreader.json"));
  EXPECT_TRUE(isSensitivePath("/.config/crosspoint/../wifi.json"));
  EXPECT_TRUE(isSensitivePath(".config/wifi.json"));
}

TEST(ProtectedPaths, NamesSdFatWouldTrimOrAliasStillMatch) {
  EXPECT_TRUE(isSensitivePath("/.config/wifi.json."));
  EXPECT_TRUE(isSensitivePath("/.config./crosspoint./opds.json"));
  EXPECT_TRUE(isSensitivePath("/ .config/ wifi.json"));
  EXPECT_TRUE(isSensitivePath("/.config ./crosspoint/koreader.json"));
  EXPECT_TRUE(isSensitivePath("/CONFIG~1/wifi.json"));
  EXPECT_TRUE(isSensitivePath("/.config/CROSSP~1/opds.json"));
  EXPECT_TRUE(isSensitivePath("/.config/crosspoint/OPDS~1.JSO"));
  EXPECT_TRUE(isSensitivePath("/.config/WIFI~1.JSO"));
  EXPECT_TRUE(isSensitivePath("/CROSSP~1/wifi.json"));
  EXPECT_TRUE(isSensitivePath("/CON~1F3A/wifi.json"));  // SdFat's alias after a collision: 4 hex digits
  EXPECT_TRUE(isSensitivePath("/.config/CRO~abcd/koreader.json"));
  EXPECT_TRUE(isSensitivePath("/.config/crosspoint/KOR~1F3A.JSO"));
  EXPECT_TRUE(isSensitivePath("/CONFIG~1"));  // the aliased folder itself (MOVE/COPY/DELETE of a store folder)
  EXPECT_FALSE(isSensitivePath("/Books/CON~ABCD/wifi.json"));  // no store lives under /Books
  EXPECT_FALSE(isSensitivePath("/Books/Photos/IMG~1.JPG"));
  EXPECT_FALSE(isSensitivePath("/.config/crosspoint/plugins/MONTH~1.JS"));
  EXPECT_FALSE(isSensitivePath("/Books/a~b.epub"));
}

TEST(ProtectedPaths, EverythingElseStaysReachable) {
  EXPECT_FALSE(isSensitivePath("/.config/crosspoint/settings.json"));
  EXPECT_FALSE(isSensitivePath("/.config/crosspoint/library.idx"));
  EXPECT_FALSE(isSensitivePath("/.config/crosspoint/month-wallpaper.json"));
  EXPECT_FALSE(isSensitivePath("/.config/microslate/ble_kb.json"));
  EXPECT_FALSE(isSensitivePath("/.fonts/Noto/Noto_14.cpfont"));
  EXPECT_FALSE(isSensitivePath("/Books/wifi.json"));
}

TEST(ProtectedPaths, PluginPathRules) {
  EXPECT_FALSE(isPluginPath("/.config/crosspoint/plugins/../koreader.json"));
  EXPECT_FALSE(isPluginPath("/.config/./wifi.json"));
  EXPECT_FALSE(isPluginPath("relative/path"));
  EXPECT_FALSE(isPluginPath("/"));
  EXPECT_TRUE(isPluginPath("/.config/crosspoint/month-wallpaper.json"));
  EXPECT_TRUE(isPluginPath("/Books/new.epub"));
}
