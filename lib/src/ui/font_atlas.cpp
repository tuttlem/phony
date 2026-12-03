#include <phony/fwk/font_atlas.hpp>

#include <SDL_ttf.h>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

namespace phony {
namespace {
std::vector<std::uint32_t> decode_utf8(std::string_view text) {
   std::vector<std::uint32_t> points;
   for (std::size_t offset = 0; offset < text.size();) {
      const auto first = static_cast<unsigned char>(text[offset]);
      std::uint32_t point = 0xFFFDU;
      std::size_t count = 1;
      if (first < 0x80U) { point = first; }
      else if ((first & 0xE0U) == 0xC0U) { point = first & 0x1FU; count = 2; }
      else if ((first & 0xF0U) == 0xE0U) { point = first & 0x0FU; count = 3; }
      else if ((first & 0xF8U) == 0xF0U) { point = first & 0x07U; count = 4; }
      else { points.push_back(point); ++offset; continue; }
      if (offset + count > text.size()) { points.push_back(point); ++offset; continue; }
      bool valid = true;
      for (std::size_t byte = 1; byte < count; ++byte) {
         const auto value = static_cast<unsigned char>(text[offset + byte]);
         if ((value & 0xC0U) != 0x80U) { valid = false; break; }
         point = (point << 6U) | (value & 0x3FU);
      }
      if (!valid || point > 0x10FFFFU || (point >= 0xD800U && point <= 0xDFFFU) ||
          (count == 2 && point < 0x80U) || (count == 3 && point < 0x800U) || (count == 4 && point < 0x10000U)) {
         points.push_back(0xFFFDU);
         ++offset;
      } else {
         points.push_back(point);
         offset += count;
      }
   }
   return points;
}
} // namespace

void text_mesh::submit(sprite_batch& batch) const {
   for (const auto& value : sprites_) batch.submit(value);
}
bool text_mesh::empty() const noexcept { return sprites_.empty(); }
std::size_t text_mesh::glyph_count() const noexcept { return sprites_.size(); }

font_atlas::font_atlas(gl_api& gl, const std::filesystem::path& path, int point_size, int width, int height)
    : gl_(gl), font_(path, point_size), width_(width), height_(height) {
   if (width <= 0 || height <= 0) throw std::invalid_argument("font atlas dimensions must be positive");
   GLuint texture = 0;
   glGenTextures(1, &texture);
   texture_ = gl_texture(texture);
   glBindTexture(GL_TEXTURE_2D, texture_.get());
   // GL leaves texture storage undefined when given a null data pointer. A
   // cleared atlas makes the one-texel gutters around glyphs reliably
   // transparent on every driver.
   const std::vector<unsigned char> transparent(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_) * 4U, 0U);
   glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width_, height_, 0, GL_RGBA, GL_UNSIGNED_BYTE, transparent.data());
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}
font_atlas::~font_atlas() = default;
void font_atlas::add_fallback(const std::filesystem::path& path, int point_size) {
   fallbacks_.push_back(std::make_unique<font>(path, point_size));
}

TTF_Font* font_atlas::face(std::size_t index) const noexcept {
   return index == 0 ? font_.get() : fallbacks_[index - 1]->get();
}

font_atlas::glyph& font_atlas::load(std::uint32_t codepoint) {
   if (const auto found = glyphs_.find(codepoint); found != glyphs_.end()) return found->second;
   TTF_Font* selected = font_.get();
   std::size_t face_index = 0;
   if (TTF_GlyphIsProvided32(selected, codepoint) == 0) {
      for (std::size_t index = 0; index < fallbacks_.size(); ++index) {
         if (TTF_GlyphIsProvided32(fallbacks_[index]->get(), codepoint) != 0) {
            selected = fallbacks_[index]->get();
            face_index = index + 1;
            break;
         }
      }
   }
   int min_x = 0, max_x = 0, min_y = 0, max_y = 0, advance = 0;
   if (TTF_GlyphMetrics32(selected, codepoint, &min_x, &max_x, &min_y, &max_y, &advance) != 0) {
      throw std::runtime_error(std::string("Unable to measure glyph: ") + TTF_GetError());
   }
   SDL_Surface* rendered = TTF_RenderGlyph32_Blended(selected, codepoint, {255, 255, 255, 255});
   if (rendered == nullptr) throw std::runtime_error(std::string("Unable to rasterize glyph: ") + TTF_GetError());
   SDL_Surface* rgba = SDL_ConvertSurfaceFormat(rendered, SDL_PIXELFORMAT_ABGR8888, 0);
   SDL_FreeSurface(rendered);
   if (rgba == nullptr) throw std::runtime_error(std::string("Unable to convert glyph: ") + SDL_GetError());
   // Leave a transparent texel around every glyph. The atlas is linearly
   // filtered; without this gutter, the final texels of a glyph interpolate
   // against its neighbour and show as faint stray pixels.
   constexpr int gutter = 1;
   const int packed_width = rgba->w + gutter * 2;
   const int packed_height = rgba->h + gutter * 2;
   if (cursor_x_ + packed_width > width_) { cursor_x_ = 0; cursor_y_ += row_height_; row_height_ = 0; }
   if (cursor_y_ + packed_height > height_) { SDL_FreeSurface(rgba); throw std::runtime_error("font atlas is full"); }
   glBindTexture(GL_TEXTURE_2D, texture_.get());
   GLint unpack_alignment = 0;
   glGetIntegerv(GL_UNPACK_ALIGNMENT, &unpack_alignment);
   glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
   glTexSubImage2D(GL_TEXTURE_2D, 0, cursor_x_ + gutter, cursor_y_ + gutter, rgba->w, rgba->h, GL_RGBA, GL_UNSIGNED_BYTE,
                   rgba->pixels);
   glPixelStorei(GL_UNPACK_ALIGNMENT, unpack_alignment);
   glyph value{{static_cast<float>(cursor_x_ + gutter) / static_cast<float>(width_), static_cast<float>(cursor_y_ + gutter) / static_cast<float>(height_),
                static_cast<float>(cursor_x_ + gutter + rgba->w) / static_cast<float>(width_),
                static_cast<float>(cursor_y_ + gutter + rgba->h) / static_cast<float>(height_)},
               rgba->w, rgba->h, min_x, max_y, advance, face_index};
   cursor_x_ += packed_width;
   row_height_ = std::max(row_height_, packed_height);
   SDL_FreeSurface(rgba);
   return glyphs_.emplace(codepoint, value).first->second;
}

text_mesh font_atlas::layout_utf8(std::string_view text, glm::vec2 position, glm::vec4 colour,
                                  float wrap_width, text_alignment alignment) {
   text_mesh result;
   struct placed_glyph { glyph* value{}; std::uint32_t codepoint{}; float x{}; };
   std::vector<std::vector<placed_glyph>> lines(1);
   std::vector<float> widths(1, 0.0F);
   std::uint32_t previous = 0;
   std::size_t previous_face = 0;
   for (const auto point : decode_utf8(text)) {
      if (point == '\n') { lines.emplace_back(); widths.push_back(0.0F); previous = 0; continue; }
      auto& value = load(point);
      int kerning = previous == 0 || previous_face != value.face ? 0
          : TTF_GetFontKerningSizeGlyphs32(face(value.face), previous, point);
      const float advance = static_cast<float>(kerning + value.advance);
      if (wrap_width > 0.0F && !lines.back().empty() && widths.back() + advance > wrap_width) {
         lines.emplace_back(); widths.push_back(0.0F); previous = 0; kerning = 0;
      }
      lines.back().push_back({&value, point, widths.back() + static_cast<float>(kerning)});
      widths.back() += static_cast<float>(kerning + value.advance);
      previous = point;
      previous_face = value.face;
   }
   const float baseline = position.y + static_cast<float>(TTF_FontAscent(font_.get()));
   for (std::size_t line = 0; line < lines.size(); ++line) {
      float offset = 0.0F;
      if (alignment == text_alignment::center) offset = -widths[line] * 0.5F;
      if (alignment == text_alignment::right) offset = -widths[line];
      const float y = baseline + static_cast<float>(line * line_height());
      for (const auto& placed : lines[line]) {
         const auto& value = *placed.value;
         if (value.width <= 0 || value.height <= 0) continue;
         result.sprites_.push_back({texture_.get(), {position.x + offset + placed.x + static_cast<float>(value.min_x), y - static_cast<float>(value.max_y)},
                                    {static_cast<float>(value.width), static_cast<float>(value.height)}, {}, value.uv, colour, 0.0F, false, false, 1});
      }
   }
   return result;
}

void font_atlas::append_utf8(sprite_batch& batch, std::string_view text, glm::vec2 position, glm::vec4 colour,
                             float wrap_width, text_alignment alignment) {
   layout_utf8(text, position, colour, wrap_width, alignment).submit(batch);
}
GLuint font_atlas::texture() const noexcept { return texture_.get(); }
int font_atlas::line_height() const noexcept { return TTF_FontLineSkip(font_.get()); }

cooked_font_atlas::cooked_font_atlas(gl_api& gl, const std::filesystem::path& path)
    : source_(pfont::load(path)), texture_(gl, static_cast<int>(source_.atlas.width), static_cast<int>(source_.atlas.height), texture_format::rgba8, source_.atlas.pixels) {
   texture_.set_filter(texture_filter::linear); texture_.set_wrap(texture_wrap::clamp_to_edge);
}
const pfont_glyph* cooked_font_atlas::glyph(unsigned char codepoint) const noexcept {
   const auto found = std::lower_bound(source_.glyphs.begin(), source_.glyphs.end(), static_cast<std::uint32_t>(codepoint),
                                       [](const pfont_glyph& value, std::uint32_t point) { return value.codepoint < point; });
   return found != source_.glyphs.end() && found->codepoint == codepoint ? &*found : nullptr;
}
glm::vec2 cooked_font_atlas::measure_ascii(std::string_view text) const {
   float width{}; for(const auto ch:text)if(const auto* value=glyph(static_cast<unsigned char>(ch)))width+=static_cast<float>(value->advance); return {width,static_cast<float>(source_.line_height)};
}
text_mesh cooked_font_atlas::layout_ascii(std::string_view text, glm::vec2 position, glm::vec4 colour) const {
   text_mesh result;
   float pen = position.x;
   const float atlas_width = static_cast<float>(source_.atlas.width);
   const float atlas_height = static_cast<float>(source_.atlas.height);
   for (const auto ch : text) {
      const auto* value = glyph(static_cast<unsigned char>(ch));
      if (value == nullptr) continue;
      if (value->width != 0 && value->height != 0) {
         const glm::vec4 uv{static_cast<float>(value->x) / atlas_width, static_cast<float>(value->y) / atlas_height,
                            static_cast<float>(value->x + value->width) / atlas_width, static_cast<float>(value->y + value->height) / atlas_height};
         result.sprites_.push_back({texture_.name(),
                                    {pen + static_cast<float>(value->min_x), position.y + static_cast<float>(source_.ascent - value->max_y)},
                                    {static_cast<float>(value->width), static_cast<float>(value->height)}, {}, uv, colour, 0.0F, false, false, 1});
      }
      pen += static_cast<float>(value->advance);
   }
   return result;
}
int cooked_font_atlas::line_height() const noexcept { return source_.line_height; }
} // namespace phony
