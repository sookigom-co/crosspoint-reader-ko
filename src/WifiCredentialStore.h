#pragma once
#include <ArduinoJson.h>
#include <PersistableStore.h>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

struct WifiCredential {
  std::string ssid;
  std::string password;  // Plaintext in memory; obfuscated with hardware key on disk
};

struct WifiCredentialSummary {
  std::string ssid;
  bool hasPassword = false;
  bool isLastConnected = false;
};

/**
 * Singleton class for storing WiFi credentials on the SD card.
 * Passwords are XOR-obfuscated with the device's unique hardware MAC address
 * and base64-encoded before writing to JSON (not cryptographically secure,
 * but prevents casual reading and ties credentials to the specific device).
 * The file sits outside /.config/crosspoint so the MicroSlate dual-boot app
 * can read and write the same list in this format.
 */
class WifiCredentialStore : public PersistableStore<WifiCredentialStore> {
 private:
  std::vector<WifiCredential> credentials;
  std::string lastConnectedSsid;
  // Protects the in-memory strings independently of PersistableStore's file
  // serialization mutex. Readers only hold this briefly and never wait on SD
  // I/O; saveToFile() snapshots under this mutex from toJson().
  mutable std::mutex credentialMutex;

  static constexpr size_t MAX_NETWORKS = 8;

  // Private constructor for singleton
  WifiCredentialStore() = default;

  friend class PersistableStore<WifiCredentialStore>;

 public:
  // Wi-Fi byte limits; MicroSlate drops longer entries from the shared wifi.json.
  static constexpr size_t MAX_SSID_LENGTH = 32;
  static constexpr size_t MAX_PASSWORD_LENGTH = 64;
  static constexpr bool isValidSsid(const std::string_view ssid) {
    return !ssid.empty() && ssid.size() <= MAX_SSID_LENGTH;
  }
  static constexpr bool isValidPassword(const std::string_view password) {
    return password.size() <= MAX_PASSWORD_LENGTH;
  }

  static const char* getFilePath() { return "/.config/wifi.json"; }
  void toJson(JsonDocument& doc) const;
  bool fromJson(JsonVariantConst doc);

  // Credential management
  bool addCredential(const std::string& ssid, const std::string& password);
  bool removeCredential(const std::string& ssid);
  std::optional<WifiCredential> findCredential(const std::string& ssid) const;
  std::optional<WifiCredential> getCredentialAt(size_t index) const;
  std::optional<std::string> getSsidAt(size_t index) const;
  size_t getCredentialCount() const;
  // Password-free snapshot for display/API consumers.
  std::vector<WifiCredentialSummary> getCredentialSummaries() const;

  // Check if a network is saved
  bool hasSavedCredential(const std::string& ssid) const;

  // Last connected network
  void setLastConnectedSsid(const std::string& ssid);
  std::string getLastConnectedSsid() const;
};

// Helper macro to access credentials store
#define WIFI_STORE WifiCredentialStore::getInstance()
