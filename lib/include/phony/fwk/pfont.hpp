#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

#include <phony/fwk/ptex.hpp>

namespace phony {

struct pfont_glyph { std::uint32_t codepoint{}; std::uint32_t x{}, y{}, width{}, height{}; std::int32_t min_x{}, max_y{}, advance{}; };
struct pfont { ptex atlas; std::int32_t ascent{}; std::int32_t line_height{}; std::vector<pfont_glyph> glyphs; [[nodiscard]] static pfont load(const std::filesystem::path& path); void save(const std::filesystem::path& path) const; };

} // namespace phony
