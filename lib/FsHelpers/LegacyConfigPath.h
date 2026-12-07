#pragma once

#include <cstddef>
#include <cstring>
#include <string>

// Folder names before and after the /.config layout; readers of stored paths call rewrite() so old paths resolve.
namespace legacy_config_path {

inline constexpr char OLD_DIR[] = "/.crosspoint";
inline constexpr char NEW_DIR[] = "/.config/crosspoint";
inline constexpr char OLD_PREFIX[] = "/.crosspoint/";
inline constexpr char NEW_PREFIX[] = "/.config/crosspoint/";

// True when `path` was rewritten.
inline bool rewrite(std::string& path) {
  constexpr size_t oldLen = sizeof(OLD_PREFIX) - 1;
  if (path.compare(0, oldLen, OLD_PREFIX) != 0) return false;
  path.replace(0, oldLen, NEW_PREFIX);
  return true;
}

// Fixed-buffer variant; clears the path when the longer prefix no longer fits.
inline bool rewrite(char* path, const size_t size) {
  constexpr size_t oldLen = sizeof(OLD_PREFIX) - 1;
  constexpr size_t newLen = sizeof(NEW_PREFIX) - 1;
  if (strncmp(path, OLD_PREFIX, oldLen) != 0) return false;
  const size_t tailLen = strlen(path + oldLen);
  if (newLen + tailLen + 1 > size) {
    path[0] = '\0';
    return true;
  }
  memmove(path + newLen, path + oldLen, tailLen + 1);
  memcpy(path, NEW_PREFIX, newLen);
  return true;
}

}  // namespace legacy_config_path
