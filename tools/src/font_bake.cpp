#include "font_bake.hpp"

#include <phony/fwk/ptex.hpp>
#include <phony/fwk/pfont.hpp>

#include <SDL.h>
#include <SDL_ttf.h>

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace phony::tools {
namespace {
struct glyph { int code{}; std::vector<std::byte> pixels; int width{}; int height{}; int x{}; int y{}; int min_x{}; int max_y{}; int advance{}; };
struct ttf_guard { ttf_guard() { if (TTF_Init() != 0) throw std::runtime_error(std::string("TTF initialisation failed: ") + TTF_GetError()); } ~ttf_guard() { TTF_Quit(); } };
}
void bake_ascii_font(const std::filesystem::path& font_path, int point_size,
                     const std::filesystem::path& output) {
   if (point_size <= 0) throw std::invalid_argument("font point size must be positive");
   ttf_guard guard;
   std::unique_ptr<TTF_Font, decltype(&TTF_CloseFont)> font(TTF_OpenFont(font_path.string().c_str(), point_size), TTF_CloseFont);
   if (!font) throw std::runtime_error(std::string("unable to open font: ") + TTF_GetError());
   std::vector<glyph> glyphs;
   for (int code = 32; code <= 126; ++code) {
      SDL_Surface* raw = TTF_RenderGlyph32_Blended(font.get(), static_cast<Uint32>(code), {255, 255, 255, 255});
      if (!raw) throw std::runtime_error(std::string("unable to rasterize font glyph: ") + TTF_GetError());
      SDL_Surface* rgba = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_ABGR8888, 0);
      SDL_FreeSurface(raw);
      if (!rgba) throw std::runtime_error(std::string("unable to convert font glyph: ") + SDL_GetError());
      glyph value; value.code = code; value.width = rgba->w; value.height = rgba->h;
      int max_x{}, min_y{};
      if (TTF_GlyphMetrics32(font.get(), static_cast<Uint32>(code), &value.min_x, &max_x, &min_y, &value.max_y, &value.advance) != 0) throw std::runtime_error("unable to measure font glyph");
      // SDL surfaces include per-glyph transparent padding. Crop to visible
      // alpha and move bearings by the crop offset, preserving one common
      // baseline for capitals, lowercase characters, punctuation, and digits.
      int left = value.width, top = value.height, right = -1, bottom = -1;
      const auto* source = static_cast<const std::byte*>(rgba->pixels);
      for (int row = 0; row < value.height; ++row) for (int column = 0; column < value.width; ++column) {
         const auto alpha = std::to_integer<unsigned char>(source[static_cast<std::ptrdiff_t>(row) * rgba->pitch + column * 4 + 3]);
         if (alpha != 0U) { left = std::min(left, column); top = std::min(top, row); right = std::max(right, column); bottom = std::max(bottom, row); }
      }
      if (right >= left) {
         const int original_width = value.width; const int original_height = value.height;
         value.width = right - left + 1; value.height = bottom - top + 1; value.min_x += left; value.max_y -= top;
         value.pixels.resize(static_cast<std::size_t>(value.width) * value.height * 4U);
         for (int row = 0; row < value.height; ++row) std::copy_n(source + static_cast<std::ptrdiff_t>(top + row) * rgba->pitch + left * 4,
                                                                    static_cast<std::size_t>(value.width) * 4U,
                                                                    value.pixels.begin() + static_cast<std::size_t>(row) * value.width * 4U);
         static_cast<void>(original_width); static_cast<void>(original_height);
      } else { value.width = 0; value.height = 0; }
      SDL_FreeSurface(rgba); glyphs.push_back(std::move(value));
   }
   constexpr std::uint32_t width = 1024;
   std::uint32_t x = 1, y = 1, row_height{};
   for (auto& glyph : glyphs) {
      if (x + static_cast<std::uint32_t>(glyph.width) + 1U > width) { x = 1; y += row_height + 2U; row_height = 0; }
      glyph.x = static_cast<int>(x); glyph.y = static_cast<int>(y); x += static_cast<std::uint32_t>(glyph.width) + 2U;
      row_height = std::max(row_height, static_cast<std::uint32_t>(glyph.height));
   }
   std::uint32_t height = 1; while (height < y + row_height + 1U) height *= 2U;
   pfont cooked; auto& atlas=cooked.atlas; atlas.width = width; atlas.height = height; atlas.colour_space = ptex_colour_space::linear;
   atlas.filter = ptex_filter::linear; atlas.wrap = ptex_wrap::clamp_to_edge;
   atlas.pixels.resize(static_cast<std::size_t>(width) * height * 4U, std::byte{0});
   for (const auto& glyph : glyphs) for (int row = 0; row < glyph.height; ++row) {
      const auto dst = (static_cast<std::size_t>(glyph.y + row) * width + static_cast<std::uint32_t>(glyph.x)) * 4U;
      std::copy_n(glyph.pixels.begin() + static_cast<std::size_t>(row) * glyph.width * 4U, static_cast<std::size_t>(glyph.width) * 4U,
                  atlas.pixels.begin() + static_cast<std::ptrdiff_t>(dst));
   }
   cooked.ascent = TTF_FontAscent(font.get());
   cooked.line_height = TTF_FontLineSkip(font.get());
   for(const auto& value:glyphs)cooked.glyphs.push_back({static_cast<std::uint32_t>(value.code),static_cast<std::uint32_t>(value.x),static_cast<std::uint32_t>(value.y),static_cast<std::uint32_t>(value.width),static_cast<std::uint32_t>(value.height),value.min_x,value.max_y,value.advance});
   cooked.save(output);
}
} // namespace phony::tools
