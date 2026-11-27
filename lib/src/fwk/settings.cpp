#include <phony/fwk/settings.hpp>

#include <SDL.h>

#include <charconv>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace phony {
namespace {
std::string trim(std::string value) {
   const auto first = value.find_first_not_of(" \t\r\n");
   if (first == std::string::npos) return {};
   const auto last = value.find_last_not_of(" \t\r\n");
   return value.substr(first, last - first + 1U);
}
bool valid_key(std::string_view value) {
   if (value.empty()) return false;
   for (const auto character : value) if (!(std::isalnum(static_cast<unsigned char>(character)) || character == '_' || character == '.')) return false;
   return true;
}
setting_value parse_value(std::string value, std::size_t line) {
   value = trim(std::move(value));
   if (value.empty()) throw std::runtime_error("invalid TOML scalar at line " + std::to_string(line));
   if (value == "true") return true;
   if (value == "false") return false;
   if (value.size() >= 2U && value.front() == '"' && value.back() == '"') {
      auto text = value.substr(1, value.size() - 2U);
      if (text.find('"') != std::string::npos || text.find('\\') != std::string::npos) throw std::runtime_error("unsupported TOML escape at line " + std::to_string(line));
      return text;
   }
   std::int64_t integer{};
   const auto [integer_end, integer_error] = std::from_chars(value.data(), value.data() + value.size(), integer);
   if (integer_error == std::errc{} && integer_end == value.data() + value.size()) return integer;
   char* end{};
   const auto decimal = std::strtod(value.c_str(), &end);
   if (end == value.c_str() + value.size()) return decimal;
   throw std::runtime_error("invalid TOML scalar at line " + std::to_string(line));
}
settings_map parse_toml(const std::filesystem::path& path) {
   std::ifstream input(path);
   if (!input) throw std::runtime_error("unable to open settings file: " + path.string());
   settings_map result;
   std::string section, line;
   for (std::size_t number = 1; std::getline(input, line); ++number) {
      const auto comment = line.find('#');
      if (comment != std::string::npos) line.resize(comment);
      line = trim(std::move(line));
      if (line.empty()) continue;
      if (line.front() == '[' && line.back() == ']') {
         section = trim(line.substr(1, line.size() - 2U));
         if (!valid_key(section)) throw std::runtime_error("invalid TOML table at line " + std::to_string(number));
         continue;
      }
      const auto equals = line.find('=');
      if (equals == std::string::npos) throw std::runtime_error("missing '=' in settings at line " + std::to_string(number));
      const auto key = trim(line.substr(0, equals));
      if (!valid_key(key)) throw std::runtime_error("invalid settings key at line " + std::to_string(number));
      const auto full_key = section.empty() ? key : section + '.' + key;
      if (!result.emplace(full_key, parse_value(line.substr(equals + 1U), number)).second) throw std::runtime_error("duplicate settings key: " + full_key);
   }
   return result;
}
std::string encode(const setting_value& value) {
   if (const auto* boolean = std::get_if<bool>(&value)) return *boolean ? "true" : "false";
   if (const auto* integer = std::get_if<std::int64_t>(&value)) return std::to_string(*integer);
   if (const auto* decimal = std::get_if<double>(&value)) return std::to_string(*decimal);
   return '"' + std::get<std::string>(value) + '"';
}
bool same_kind(const setting_value& left, const setting_value& right) { return left.index() == right.index(); }
}

std::filesystem::path platform_preferences_path(std::string_view organisation, std::string_view application) {
   if (organisation.empty() || application.empty()) throw std::invalid_argument("preference organisation and application must not be empty");
   char* raw = SDL_GetPrefPath(std::string(organisation).c_str(), std::string(application).c_str());
   if (raw == nullptr) throw std::runtime_error(std::string("unable to find platform preference path: ") + SDL_GetError());
   std::filesystem::path result(raw);
   SDL_free(raw);
   std::error_code error;
   std::filesystem::create_directories(result, error);
   if (error) throw std::runtime_error("unable to create platform preference path: " + error.message());
   return result;
}

settings::settings(std::map<std::string, settings_schema_entry, std::less<>> schema, std::int64_t current_version)
    : schema_(std::move(schema)), current_version_(current_version) {
   if (current_version_ < 1) throw std::invalid_argument("settings version must be positive");
   if (schema_.contains("settings_version")) throw std::invalid_argument("settings_version is reserved");
   load_defaults();
}
void settings::add_migration(std::int64_t from_version, settings_migration migration) {
   if (from_version < 1 || from_version >= current_version_ || !migration) throw std::invalid_argument("invalid settings migration");
   if (!migrations_.emplace(from_version, std::move(migration)).second) throw std::invalid_argument("duplicate settings migration");
}
void settings::load_defaults() {
   values_.clear();
   for (const auto& [key, entry] : schema_) values_.emplace(key, entry.default_value);
}
void settings::merge(const settings_map& incoming, bool user_layer) {
   for (const auto& [key, value] : incoming) {
      const auto schema = schema_.find(key);
      if (schema == schema_.end()) throw std::runtime_error("unknown settings key: " + key);
      if (user_layer && !schema->second.user_editable) throw std::runtime_error("settings key is not user editable: " + key);
      if (!same_kind(schema->second.default_value, value)) throw std::runtime_error("settings type mismatch: " + key);
      values_[key] = value;
   }
}
void settings::migrate(settings_map& incoming) const {
   std::int64_t version = current_version_;
   if (const auto found = incoming.find("settings_version"); found != incoming.end()) {
      const auto* stored = std::get_if<std::int64_t>(&found->second);
      if (stored == nullptr || *stored < 1 || *stored > current_version_) throw std::runtime_error("unsupported settings version");
      version = *stored;
      incoming.erase(found);
   }
   while (version < current_version_) {
      const auto migration = migrations_.find(version);
      if (migration == migrations_.end()) throw std::runtime_error("missing settings migration from version " + std::to_string(version));
      migration->second(incoming);
      ++version;
   }
}
void settings::load_user(const std::filesystem::path& path) {
   recovered_from_backup_ = false;
   try { auto values = parse_toml(path); migrate(values); merge(values, true); }
   catch (const std::exception& primary_error) {
      const auto backup = path.string() + ".bak";
      if (!std::filesystem::exists(backup)) {
         throw std::runtime_error(path.string() + ": " + primary_error.what());
      }
      try {
         auto values = parse_toml(backup); migrate(values); merge(values, true);
         recovered_from_backup_ = true;
      } catch (const std::exception& backup_error) {
         throw std::runtime_error(path.string() + ": " + primary_error.what() +
                                  "; backup " + backup + ": " + backup_error.what());
      }
   }
}
void settings::apply_cli_override(std::string_view assignment) {
   const auto equals = assignment.find('=');
   if (equals == std::string_view::npos) throw std::invalid_argument("settings override must be key=value");
   const auto key = trim(std::string(assignment.substr(0, equals)));
   if (!valid_key(key)) throw std::invalid_argument("invalid settings override key");
   merge({{key, parse_value(std::string(assignment.substr(equals + 1U)), 0)}}, false);
}
void settings::save_user(const std::filesystem::path& path) const {
   const auto temporary = path.string() + ".tmp";
   const auto backup = path.string() + ".bak";
   std::ofstream output(temporary, std::ios::trunc);
   if (!output) throw std::runtime_error("unable to write settings file: " + temporary);
   output << "settings_version = " << current_version_ << '\n';
   for (const auto& [key, value] : values_) {
      const auto schema = schema_.find(key);
      if (schema != schema_.end() && schema->second.user_editable) output << key << " = " << encode(value) << '\n';
   }
   output.close();
   if (!output) throw std::runtime_error("unable to finish settings file: " + temporary);
   std::error_code error;
   if (std::filesystem::exists(path)) std::filesystem::copy_file(path, backup, std::filesystem::copy_options::overwrite_existing, error);
   if (error) throw std::runtime_error("unable to back up settings file: " + error.message());
   std::filesystem::rename(temporary, path, error);
   if (error) {
      std::filesystem::remove(path, error);
      error.clear();
      std::filesystem::rename(temporary, path, error);
   }
   if (error) throw std::runtime_error("unable to replace settings file: " + error.message());
}
const settings_map& settings::values() const noexcept { return values_; }
const setting_value& settings::get(std::string_view key) const {
   const auto value = values_.find(key);
   if (value == values_.end()) throw std::out_of_range("unknown settings key: " + std::string(key));
   return value->second;
}
bool settings::recovered_from_backup() const noexcept { return recovered_from_backup_; }
} // namespace phony
