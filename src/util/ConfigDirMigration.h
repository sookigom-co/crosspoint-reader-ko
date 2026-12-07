#pragma once

// One-time move of a card written before the /.config layout: /.crosspoint
// becomes /.config/crosspoint and its wifi.json the shared /.config/wifi.json.
namespace ConfigDirMigration {

// Runs after the card is mounted and before any store is read; a no-op on migrated cards.
void migrateLegacyLayout();

}  // namespace ConfigDirMigration
