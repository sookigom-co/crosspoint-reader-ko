#pragma once

#include <cstddef>
#include <cstring>
#include <map>
#include <string>
#include <vector>

// In-memory card: path -> entry. Models the SdFat rules the migration relies
// on: mkdir fails on an existing folder, rename needs the new parent, and
// rmdir only removes an empty folder.
namespace fake {

struct Entry {
  bool directory = false;
  size_t bytes = 0;
};

inline std::map<std::string, Entry> entries;
inline bool failRename = false;
// Fails the next rename after creating the empty target, as SdFat does when it stops after mkdir.
inline bool failRenameOnceLeavingStub = false;
inline std::vector<std::string> renames;

inline void reset() {
  entries.clear();
  failRename = false;
  failRenameOnceLeavingStub = false;
  renames.clear();
}

inline void addDir(const std::string& path) { entries[path] = {true, 0}; }
inline void addFile(const std::string& path, const size_t bytes = 1) { entries[path] = {false, bytes}; }

inline std::vector<std::string> childrenOf(const std::string& dir) {
  std::vector<std::string> children;
  const std::string prefix = dir + "/";
  for (const auto& [path, entry] : entries) {
    if (path.compare(0, prefix.size(), prefix) == 0 && path.find('/', prefix.size()) == std::string::npos) {
      children.push_back(path);
    }
  }
  return children;
}

}  // namespace fake

class HalFile {
 public:
  std::string path;
  bool present = false;
  size_t pos = 0;

  explicit operator bool() const { return present; }
  bool isDirectory() const {
    const auto it = fake::entries.find(path);
    return it != fake::entries.end() && it->second.directory;
  }
  size_t size() const {
    const auto it = fake::entries.find(path);
    return it != fake::entries.end() ? it->second.bytes : 0;
  }
  bool close() {
    present = false;
    return true;
  }
  HalFile openNextFile() {
    HalFile child;
    const auto children = fake::childrenOf(path);
    if (pos < children.size()) {
      child.path = children[pos++];
      child.present = true;
    }
    return child;
  }
};

class HalStorage {
 public:
  static HalStorage& getInstance() {
    static HalStorage storage;
    return storage;
  }

  bool exists(const char* path) const { return fake::entries.count(path) != 0; }

  HalFile open(const char* path) {
    HalFile file;
    file.path = path;
    file.present = exists(path);
    return file;
  }

  bool mkdir(const char* path, bool = true) {
    if (exists(path)) return false;
    fake::addDir(path);
    return true;
  }

  bool remove(const char* path) {
    const auto it = fake::entries.find(path);
    if (it == fake::entries.end() || it->second.directory) return false;
    fake::entries.erase(it);
    return true;
  }

  bool rmdir(const char* path) {
    const auto it = fake::entries.find(path);
    if (it == fake::entries.end() || !it->second.directory || !fake::childrenOf(path).empty()) return false;
    fake::entries.erase(it);
    return true;
  }

  bool rename(const char* from, const char* to) {
    fake::renames.push_back(std::string(from) + " -> " + to);
    const std::string target(to);
    const std::string parent = target.substr(0, target.find_last_of('/'));
    if (fake::failRename || !exists(from) || exists(to) || (!parent.empty() && !exists(parent.c_str()))) {
      return false;
    }
    if (fake::failRenameOnceLeavingStub) {
      fake::failRenameOnceLeavingStub = false;
      fake::addDir(target);
      return false;
    }
    const std::string prefix = std::string(from) + "/";
    std::map<std::string, fake::Entry> moved;
    for (auto it = fake::entries.begin(); it != fake::entries.end();) {
      if (it->first == from || it->first.compare(0, prefix.size(), prefix) == 0) {
        moved[target + it->first.substr(std::strlen(from))] = it->second;
        it = fake::entries.erase(it);
      } else {
        ++it;
      }
    }
    fake::entries.insert(moved.begin(), moved.end());
    return true;
  }
};

#define Storage HalStorage::getInstance()
