#pragma once

#include <string>
#include <vector>

#include "HalStorage.h"

// Records what the migration asks of the real store.
class WifiCredentialStore {
 public:
  static WifiCredentialStore& getInstance() {
    static WifiCredentialStore store;
    return store;
  }

  static const char* getFilePath() { return "/.config/wifi.json"; }

  int loads = 0;
  bool loadResult = true;
  std::vector<std::string> imports;
  bool importResult = true;

  void reset() {
    loads = 0;
    loadResult = true;
    imports.clear();
    importResult = true;
  }

  bool loadFromFile() {
    loads++;
    return loadResult && Storage.exists(getFilePath());
  }

  // The real store saves the merged list to its own file before deleting the imported one.
  bool importLegacyFile(const char* path) {
    imports.emplace_back(path);
    if (!importResult) return false;
    if (!Storage.exists(getFilePath())) fake::addFile(getFilePath());
    return Storage.remove(path);
  }
};

#define WIFI_STORE WifiCredentialStore::getInstance()
