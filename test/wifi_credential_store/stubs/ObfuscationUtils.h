#pragma once

#include <string>

// Host stand-in: passwords stay plaintext so tests can read the saved JSON.
namespace obfuscation {
inline std::string obfuscateToBase64(const std::string& plaintext) { return plaintext; }
}  // namespace obfuscation
