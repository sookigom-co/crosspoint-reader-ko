#include "ConfigDirMigration.h"

#include <HalStorage.h>
#include <LegacyConfigPath.h>
#include <Logging.h>

#include "WifiCredentialStore.h"

namespace ConfigDirMigration {

namespace {

constexpr const char* LEGACY_DIR = legacy_config_path::OLD_DIR;
constexpr const char* CONFIG_DIR = "/.config";
constexpr const char* APP_DIR = legacy_config_path::NEW_DIR;
constexpr const char* MOVED_WIFI_FILE = "/.config/crosspoint/wifi.json";

// Removes what an interrupted earlier move can leave at `path`: an empty folder or a 0-byte file.
bool removeStub(const char* path) {
  HalFile entry = Storage.open(path);
  if (!entry) return false;
  const bool isDir = entry.isDirectory();
  bool empty = false;
  if (isDir) {
    HalFile child = entry.openNextFile();
    empty = !child;
  } else {
    empty = entry.size() == 0;
  }
  entry.close();
  if (!empty) return false;
  return isDir ? Storage.rmdir(path) : Storage.remove(path);
}

void moveAppDir() {
  if (!Storage.exists(LEGACY_DIR)) return;
  if (Storage.exists(APP_DIR) && !removeStub(APP_DIR)) {
    // Both folders hold data (an older build re-created the old one, or a move was interrupted); nothing is merged.
    LOG_ERR("CFG", "%s kept: %s already has content, the device uses the new folder", LEGACY_DIR, APP_DIR);
    return;
  }
  // SdFat's rename does not create the new parent, and mkdir fails on an existing folder.
  if (!Storage.exists(CONFIG_DIR) && !Storage.mkdir(CONFIG_DIR)) {
    LOG_ERR("CFG", "Failed to create %s", CONFIG_DIR);
    return;
  }
  // Retried once for a transient card error; a failed attempt can leave an empty new folder behind.
  if (!Storage.rename(LEGACY_DIR, APP_DIR)) {
    removeStub(APP_DIR);
    if (!Storage.rename(LEGACY_DIR, APP_DIR)) {
      LOG_ERR("CFG", "Failed to move %s to %s", LEGACY_DIR, APP_DIR);
      return;
    }
  }
  LOG_INF("CFG", "Moved %s to %s", LEGACY_DIR, APP_DIR);
}

void moveWifiFile() {
  if (!Storage.exists(MOVED_WIFI_FILE) || removeStub(MOVED_WIFI_FILE)) return;
  const char* shared = WifiCredentialStore::getFilePath();
  // A shared file that cannot be read now must not be replaced by ours.
  if (Storage.exists(shared) && !removeStub(shared) && !WIFI_STORE.loadFromFile()) {
    LOG_ERR("CFG", "%s unreadable; keeping %s for a later boot", shared, MOVED_WIFI_FILE);
    return;
  }
  // Merged through the store instead of renamed: the old file is deleted only after the merged list is saved.
  if (!WIFI_STORE.importLegacyFile(MOVED_WIFI_FILE)) LOG_ERR("CFG", "Failed to import %s", MOVED_WIFI_FILE);
}

}  // namespace

void migrateLegacyLayout() {
  moveAppDir();
  moveWifiFile();
}

}  // namespace ConfigDirMigration
