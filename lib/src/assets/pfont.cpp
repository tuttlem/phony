#include <phony/fwk/pfont.hpp>
#include <phony/asset_format/container.hpp>

#include <algorithm>
#include <stdexcept>

namespace phony {
namespace { constexpr auto magic = asset_format::make_magic('P','F','N','T'); }

void pfont::save(const std::filesystem::path& path) const {
   if (atlas.width == 0 || atlas.height == 0 || atlas.pixels.size() != static_cast<std::size_t>(atlas.width) * atlas.height * 4U || ascent <= 0 || line_height <= 0) throw std::invalid_argument("invalid PFNT atlas");
   asset_format::writer out; out.write_u32(atlas.width); out.write_u32(atlas.height); out.write_i32(ascent); out.write_i32(line_height); out.write_u32(static_cast<std::uint32_t>(glyphs.size())); out.write_u64(atlas.pixels.size()); out.write_bytes(atlas.pixels);
   for (const auto& glyph : glyphs) { out.write_u32(glyph.codepoint); out.write_u32(glyph.x); out.write_u32(glyph.y); out.write_u32(glyph.width); out.write_u32(glyph.height); out.write_i32(glyph.min_x); out.write_i32(glyph.max_y); out.write_i32(glyph.advance); }
   asset_format::write_container(path, magic, 2, out.bytes());
}
pfont pfont::load(const std::filesystem::path& path) {
   const auto container=asset_format::read_container(path); asset_format::require_type(container,magic,2); asset_format::reader in(container.payload); pfont result; result.atlas.width=in.read_u32(); result.atlas.height=in.read_u32(); result.ascent=in.read_i32(); result.line_height=in.read_i32(); const auto count=in.read_u32(); const auto bytes=in.read_u64();
   const auto expected=static_cast<std::uint64_t>(result.atlas.width)*result.atlas.height*4U; if(!result.atlas.width||!result.atlas.height||result.ascent<=0||result.line_height<=0||count>100000U||bytes!=expected||bytes>in.remaining())throw std::runtime_error("invalid PFNT layout"); result.atlas.pixels=in.read_bytes(static_cast<std::size_t>(bytes)); result.atlas.filter=ptex_filter::linear;result.atlas.wrap=ptex_wrap::clamp_to_edge; result.glyphs.reserve(count);
   for(std::uint32_t i=0;i<count;++i){pfont_glyph g{in.read_u32(),in.read_u32(),in.read_u32(),in.read_u32(),in.read_u32(),in.read_i32(),in.read_i32(),in.read_i32()};if(g.x+g.width>result.atlas.width||g.y+g.height>result.atlas.height||g.advance<0)throw std::runtime_error("invalid PFNT glyph");result.glyphs.push_back(g);} in.require_finished(); std::sort(result.glyphs.begin(),result.glyphs.end(),[](auto&a,auto&b){return a.codepoint<b.codepoint;});return result;
}
} // namespace phony
