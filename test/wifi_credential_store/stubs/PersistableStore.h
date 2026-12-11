#pragma once

#include <ArduinoJson.h>

#include <cstring>
#include <mutex>
#include <string>

// Host stand-in: records saves in memory; extractPassword reads password_obf as plaintext.
template <typename T>
class PersistableStore {
 protected:
  PersistableStore() = default;
  ~PersistableStore() = default;

  void requestResave() { resaveRequested = true; }

  static std::string extractPassword(JsonVariantConst doc, bool&, const size_t maxLength, bool& valid) {
    const char* password = doc["password_obf"] | "";
    valid = strlen(password) <= maxLength;
    return valid ? password : "";
  }

 public:
  PersistableStore(const PersistableStore&) = delete;
  PersistableStore& operator=(const PersistableStore&) = delete;

  static T& getInstance() {
    static T instance;
    return instance;
  }

  bool saveToFile() const {
    JsonDocument doc;
    static_cast<const T*>(this)->toJson(doc);
    savedJson.clear();
    serializeJson(doc, savedJson);
    ++saveCount;
    return true;
  }

  bool resaveRequested = false;
  mutable int saveCount = 0;
  mutable std::string savedJson;
};
