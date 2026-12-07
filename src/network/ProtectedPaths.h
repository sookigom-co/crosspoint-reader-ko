#pragma once

#include <ctype.h>
#include <string.h>
#include <strings.h>

#include <string>

// Credential stores no web request (file manager, plugin endpoints) or plugin
// manifest may read or write: their passwords are obfuscated with a device
// key, so the files must stay on the device. Mirrors the getFilePath() of
// WifiCredentialStore, OpdsServerStore and KOReaderCredentialStore. The old
// /.crosspoint spellings stay listed because that folder can remain on a card
// next to the new one, and wifi.json passes through /.config/crosspoint during
// the first-boot move. Prefix match, so the stores' temp/backup siblings are
// covered too.
namespace protectedpaths {

inline constexpr const char* SENSITIVE_FILES[] = {"/.config/wifi.json",
                                                  "/.config/crosspoint/opds.json",
                                                  "/.config/crosspoint/koreader.json",
                                                  "/.config/crosspoint/wifi.json",
                                                  "/.crosspoint/wifi.json",
                                                  "/.crosspoint/opds.json",
                                                  "/.crosspoint/koreader.json"};

// SdFat also opens a name by its generated 8.3 alias (".config" is CONFIG~1, or
// CON~1F3A after a collision), which no spelling check can map back to the long name.
inline bool isShortAlias(const char* first, const char* last) {
  const char* tilde = static_cast<const char*>(memchr(first, '~', static_cast<size_t>(last - first)));
  if (!tilde || tilde + 1 >= last || !isxdigit(static_cast<unsigned char>(tilde[1]))) return false;
  const char* dot = static_cast<const char*>(memchr(first, '.', static_cast<size_t>(last - first)));
  const size_t base = static_cast<size_t>((dot ? dot : last) - first);
  const size_t ext = dot ? static_cast<size_t>(last - dot - 1) : 0;
  return base <= 8 && ext <= 3;
}

// True when a credential store lives in `dir` or below it (`dir` is canonical,
// without a trailing slash; "" is the root).
inline bool isStoreDirectory(const std::string& dir) {
  for (const char* file : SENSITIVE_FILES) {
    if (strncasecmp(dir.c_str(), file, dir.size()) == 0 && file[dir.size()] == '/') return true;
  }
  return false;
}

inline bool isSensitivePath(const char* path) {
  // Canonicalise first ("//", "/./" and ".." would otherwise dodge the prefix
  // match while still opening the same file).
  std::string canon;
  canon.reserve(strlen(path) + 1);
  for (const char* seg = path; *seg;) {
    while (*seg == '/') seg++;
    const char* end = strchr(seg, '/');
    const size_t len = end ? static_cast<size_t>(end - seg) : strlen(seg);
    if (len == 2 && seg[0] == '.' && seg[1] == '.') {
      const size_t slash = canon.rfind('/');
      canon.erase(slash == std::string::npos ? 0 : slash);
    } else {
      // SdFat skips leading spaces and drops trailing dots and spaces when it
      // opens a name, so compare the name it would actually open.
      const char* first = seg;
      const char* last = seg + len;
      while (first < last && *first == ' ') first++;
      while (last > first && (last[-1] == '.' || last[-1] == ' ')) last--;
      // An alias cannot be mapped back, so refuse it wherever it could name a
      // store or one of the folders above a store.
      if (isShortAlias(first, last) && isStoreDirectory(canon)) return true;
      if (first < last) {
        canon += '/';
        canon.append(first, static_cast<size_t>(last - first));
      }
    }
    seg += len;
  }
  for (const char* file : SENSITIVE_FILES) {
    // FAT names are case-insensitive.
    if (strncasecmp(canon.c_str(), file, strlen(file)) == 0) return true;
  }
  return false;
}

// A plugin-supplied path (web request or device.json): absolute, no parent
// refs, not a credential store.
inline bool isPluginPath(const std::string& p) {
  return p.size() > 1 && p[0] == '/' && p.find("..") == std::string::npos && !isSensitivePath(p.c_str());
}

}  // namespace protectedpaths
