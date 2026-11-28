#pragma once

#include <cstdint>
#include <filesystem>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

#include <phony/fwk/resources.hpp>
#include <phony/fwk/gpu_resources.hpp>
#include <phony/fwk/sprite_batch.hpp>
#include <phony/fwk/pfont.hpp>

#include <SDL_ttf.h>

namespace phony {

enum class text_alignment { left, center, right };

// A reusable sequence of atlas-backed text sprites. It remains valid while its
// originating font_atlas remains alive and its atlas is not rebuilt.
class text_mesh {
 public:
   void submit(sprite_batch& batch) const;
   [[nodiscard]] bool empty() const noexcept;
   [[nodiscard]] std::size_t glyph_count() const noexcept;
 private:
   friend class font_atlas;
   friend class cooked_font_atlas;
   std::vector<sprite> sprites_;
};

// Runtime-only cooked counterpart to font_atlas. It loads PFNT, never opens a
// TTF, and exposes bounds so games do not need hand-tuned text offsets.
class cooked_font_atlas {
 public:
   cooked_font_atlas(gl_api& gl, const std::filesystem::path& path);
   [[nodiscard]] text_mesh layout_ascii(std::string_view text, glm::vec2 position, glm::vec4 colour) const;
   [[nodiscard]] glm::vec2 measure_ascii(std::string_view text) const;
   [[nodiscard]] int line_height() const noexcept;
 private:
   [[nodiscard]] const pfont_glyph* glyph(unsigned char codepoint) const noexcept;
   pfont source_; texture_2d texture_;
};

// SDL_ttf-backed UTF-8 glyph cache packed into one RGBA atlas texture.
class font_atlas {
 public:
   font_atlas(gl_api& gl, const std::filesystem::path& path, int point_size, int width = 1024, int height = 1024);
   ~font_atlas();
   font_atlas(const font_atlas&) = delete;
   font_atlas& operator=(const font_atlas&) = delete;
   void add_fallback(const std::filesystem::path& path, int point_size);
   [[nodiscard]] text_mesh layout_utf8(std::string_view text, glm::vec2 position, glm::vec4 colour,
                                       float wrap_width = 0.0F, text_alignment alignment = text_alignment::left);
   void append_utf8(sprite_batch& batch, std::string_view text, glm::vec2 position, glm::vec4 colour,
                    float wrap_width = 0.0F, text_alignment alignment = text_alignment::left);
   [[nodiscard]] GLuint texture() const noexcept;
   [[nodiscard]] int line_height() const noexcept;
 private:
   struct glyph {
      glm::vec4 uv{};
      int width{};
      int height{};
      int min_x{};
      int max_y{};
      int advance{};
      std::size_t face{};
   };
   [[nodiscard]] glyph& load(std::uint32_t codepoint);
   [[nodiscard]] TTF_Font* face(std::size_t index) const noexcept;
   gl_api& gl_;
   font font_;
   std::vector<std::unique_ptr<font>> fallbacks_;
   gl_texture texture_;
   int width_{};
   int height_{};
   int cursor_x_{};
   int cursor_y_{};
   int row_height_{};
   std::unordered_map<std::uint32_t, glyph> glyphs_;
};

} // namespace phony
