#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace phony {

// A deliberately data-only TOML subset for application settings. It accepts
// scalar bool/integer/float/string values and [table] headings; it never
// evaluates code or follows includes.
using setting_value = std::variant<bool, std::int64_t, double, std::string>;
using settings_map = std::map<std::string, setting_value, std::less<>>;
using settings_migration = std::function<void(settings_map&)>;

[[nodiscard]] std::filesystem::path platform_preferences_path(std::string_view organisation, std::string_view application);

struct settings_schema_entry {
   setting_value default_value;
   bool user_editable{true};
};

class settings {
 public:
   explicit settings(std::map<std::string, settings_schema_entry, std::less<>> schema = {}, std::int64_t current_version = 1);
   void add_migration(std::int64_t from_version, settings_migration migration);
   void load_defaults();
   void load_user(const std::filesystem::path& path);
   void apply_cli_override(std::string_view assignment);
   void save_user(const std::filesystem::path& path) const;
   [[nodiscard]] const settings_map& values() const noexcept;
   [[nodiscard]] const setting_value& get(std::string_view key) const;
   [[nodiscard]] bool recovered_from_backup() const noexcept;
 private:
   void merge(const settings_map& values, bool user_layer);
   void migrate(settings_map& values) const;
   std::map<std::string, settings_schema_entry, std::less<>> schema_;
   settings_map values_;
   std::map<std::int64_t, settings_migration> migrations_;
   std::int64_t current_version_{};
   bool recovered_from_backup_{};
};

} // namespace phony
