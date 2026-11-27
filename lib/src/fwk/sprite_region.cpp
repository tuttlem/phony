#include <phony/fwk/sprite_region.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <variant>
#include <vector>

namespace phony {
namespace {
struct json_value {
   using object = std::map<std::string, json_value, std::less<>>;
   using array = std::vector<json_value>;
   std::variant<std::nullptr_t, bool, double, std::string, object, array> value;
};

class json_reader {
 public:
   explicit json_reader(std::string_view source) : source_(source) {}
   [[nodiscard]] json_value parse() {
      auto result = value(); skip();
      if (offset_ != source_.size()) fail("unexpected trailing content");
      return result;
   }
 private:
   [[nodiscard]] json_value value() {
      skip();
      if (offset_ == source_.size()) fail("unexpected end of input");
      if (source_[offset_] == '{') return object_value();
      if (source_[offset_] == '[') return array_value();
      if (source_[offset_] == '"') return {string()};
      if (source_.substr(offset_, 4) == "true") { offset_ += 4; return {true}; }
      if (source_.substr(offset_, 5) == "false") { offset_ += 5; return {false}; }
      if (source_.substr(offset_, 4) == "null") { offset_ += 4; return {nullptr}; }
      const auto begin = offset_;
      while (offset_ < source_.size() && std::string_view("-+.0123456789eE").find(source_[offset_]) != std::string_view::npos) ++offset_;
      if (begin == offset_) fail("expected value");
      try { return {std::stod(std::string(source_.substr(begin, offset_ - begin)))}; }
      catch (const std::exception&) { fail("invalid number"); }
   }
   [[nodiscard]] json_value object_value() {
      consume('{'); json_value::object result; skip();
      if (take('}')) return {std::move(result)};
      do { skip(); const auto key = string(); skip(); consume(':'); result.emplace(key, value()); skip(); } while (take(','));
      consume('}'); return {std::move(result)};
   }
   [[nodiscard]] json_value array_value() {
      consume('['); json_value::array result; skip();
      if (take(']')) return {std::move(result)};
      do { result.push_back(value()); skip(); } while (take(','));
      consume(']'); return {std::move(result)};
   }
   [[nodiscard]] std::string string() {
      consume('"'); std::string result;
      while (offset_ < source_.size() && source_[offset_] != '"') {
         if (source_[offset_] == '\\') fail("escaped JSON strings are unsupported in atlas keys");
         result.push_back(source_[offset_++]);
      }
      consume('"'); return result;
   }
   void skip() { while (offset_ < source_.size() && std::isspace(static_cast<unsigned char>(source_[offset_]))) ++offset_; }
   [[nodiscard]] bool take(char character) { if (offset_ < source_.size() && source_[offset_] == character) { ++offset_; return true; } return false; }
   void consume(char character) { if (!take(character)) fail("unexpected token"); }
   [[noreturn]] void fail(std::string_view message) const { throw std::runtime_error("invalid atlas JSON: " + std::string(message)); }
   std::string_view source_; std::size_t offset_{};
};

const json_value::object& object(const json_value& value, std::string_view name) {
   if (const auto* result = std::get_if<json_value::object>(&value.value)) return *result;
   throw std::runtime_error("invalid atlas JSON: expected object for " + std::string(name));
}
const json_value& member(const json_value::object& value, std::string_view name) {
   if (const auto found = value.find(name); found != value.end()) return found->second;
   throw std::runtime_error("invalid atlas JSON: missing " + std::string(name));
}
float number(const json_value::object& value, std::string_view name) {
   if (const auto* result = std::get_if<double>(&member(value, name).value)) return static_cast<float>(*result);
   throw std::runtime_error("invalid atlas JSON: expected number for " + std::string(name));
}
bool boolean_or(const json_value::object& value, std::string_view name, bool fallback = false) {
   const auto found = value.find(name);
   if (found == value.end()) return fallback;
   if (const auto* result = std::get_if<bool>(&found->second.value)) return *result;
   throw std::runtime_error("invalid atlas JSON: expected boolean for " + std::string(name));
}
} // namespace

sprite_atlas sprite_atlas::from_json(const std::filesystem::path& path, glm::ivec2 texture_size) {
   if (texture_size.x <= 0 || texture_size.y <= 0) throw std::invalid_argument("atlas texture dimensions must be positive");
   const auto texture_width = static_cast<float>(texture_size.x);
   const auto texture_height = static_cast<float>(texture_size.y);
   std::ifstream input(path);
   if (!input) throw std::runtime_error("unable to open atlas JSON: " + path.string());
   const std::string source((std::istreambuf_iterator<char>(input)), {});
   const auto root = object(json_reader(source).parse(), "root");
   const auto& frames = object(member(root, "frames"), "frames");
   sprite_atlas result;
   for (const auto& [name, entry_value] : frames) {
      const auto& entry = object(entry_value, name);
      const auto& frame = object(member(entry, "frame"), "frame");
      const float x = number(frame, "x"), y = number(frame, "y"), width = number(frame, "w"), height = number(frame, "h");
      if (width <= 0.0F || height <= 0.0F || x < 0.0F || y < 0.0F || x + width > texture_width || y + height > texture_height)
         throw std::runtime_error("invalid atlas JSON: frame outside texture for " + name);
      sprite_region region;
      region.uv = {x / texture_width, y / texture_height, (x + width) / texture_width, (y + height) / texture_height};
      region.frame_size = {width, height}; region.source_size = region.frame_size;
      region.rotated = boolean_or(entry, "rotated");
      if (boolean_or(entry, "trimmed")) {
         const auto& trim = object(member(entry, "spriteSourceSize"), "spriteSourceSize");
         const auto& source_size = object(member(entry, "sourceSize"), "sourceSize");
         region.trim_offset = {number(trim, "x"), number(trim, "y")};
         region.source_size = {number(source_size, "w"), number(source_size, "h")};
      }
      result.regions_.emplace(name, region);
   }
   return result;
}
bool sprite_atlas::contains(std::string_view name) const noexcept { return regions_.contains(std::string(name)); }
const sprite_region& sprite_atlas::region(std::string_view name) const {
   if (const auto found = regions_.find(std::string(name)); found != regions_.end()) return found->second;
   throw std::out_of_range("sprite region not found: " + std::string(name));
}

std::vector<panel_slice> sprite_region::tile(glm::vec2 position, glm::vec2 size) const {
   if (frame_size.x <= 0.0F || frame_size.y <= 0.0F) throw std::invalid_argument("tiled sprite requires a positive frame size");
   if (size.x <= 0.0F || size.y <= 0.0F) throw std::invalid_argument("tiled sprite size must be positive");
   if (rotated) throw std::invalid_argument("rotated atlas regions require UV rotation support before tiling");
   const auto columns = static_cast<int>(std::ceil(size.x / frame_size.x));
   const auto rows = static_cast<int>(std::ceil(size.y / frame_size.y));
   std::vector<panel_slice> result;
   result.reserve(static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows));
   const auto du = uv.z - uv.x;
   const auto dv = uv.w - uv.y;
   for (int row = 0; row < rows; ++row) for (int column = 0; column < columns; ++column) {
      const auto x = static_cast<float>(column) * frame_size.x;
      const auto y = static_cast<float>(row) * frame_size.y;
      const auto width = std::min(frame_size.x, size.x - x);
      const auto height = std::min(frame_size.y, size.y - y);
      result.push_back({position + glm::vec2{x, y}, {width, height},
                        {uv.x, uv.y, uv.x + du * width / frame_size.x, uv.y + dv * height / frame_size.y}});
   }
   return result;
}

nine_slice::nine_slice(sprite_region region, float left, float top, float right, float bottom)
    : region_(region), left_(left), top_(top), right_(right), bottom_(bottom) {
   if (region.source_size.x <= 0.0F || region.source_size.y <= 0.0F || left < 0.0F || top < 0.0F || right < 0.0F || bottom < 0.0F ||
       left + right > region.source_size.x || top + bottom > region.source_size.y) throw std::invalid_argument("invalid nine slice borders");
}
std::array<panel_slice, 9> nine_slice::layout(glm::vec2 position, glm::vec2 size) const {
   if (size.x <= 0.0F || size.y <= 0.0F) throw std::invalid_argument("nine slice size must be positive");
   const float center_width = std::max(0.0F, size.x - left_ - right_);
   const float center_height = std::max(0.0F, size.y - top_ - bottom_);
   const std::array<float, 4> xs = {position.x, position.x + left_, position.x + left_ + center_width, position.x + size.x};
   const std::array<float, 4> ys = {position.y, position.y + top_, position.y + top_ + center_height, position.y + size.y};
   const float du = region_.uv.z - region_.uv.x;
   const float dv = region_.uv.w - region_.uv.y;
   const std::array<float, 4> us = {region_.uv.x, region_.uv.x + du * left_ / region_.source_size.x,
                                    region_.uv.z - du * right_ / region_.source_size.x, region_.uv.z};
   const std::array<float, 4> vs = {region_.uv.y, region_.uv.y + dv * top_ / region_.source_size.y,
                                    region_.uv.w - dv * bottom_ / region_.source_size.y, region_.uv.w};
   std::array<panel_slice, 9> result{};
   std::size_t index = 0;
   for (std::size_t row = 0; row < 3; ++row) for (std::size_t column = 0; column < 3; ++column) {
      result[index++] = {{xs[column], ys[row]}, {xs[column + 1] - xs[column], ys[row + 1] - ys[row]},
                         {us[column], vs[row], us[column + 1], vs[row + 1]}};
   }
   return result;
}
} // namespace phony
