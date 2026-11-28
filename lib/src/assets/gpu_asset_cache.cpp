#include <phony/fwk/gpu_asset_cache.hpp>
#include <phony/fwk/ptex.hpp>

#include <algorithm>
#include <stdexcept>

namespace phony {
gpu_asset_cache::gpu_asset_cache(asset_registry& assets, std::size_t texture_budget)
    : assets_(assets), texture_budget_(texture_budget) {}
void gpu_asset_cache::queue_upload(asset_handle handle) {
   if (handle.type != asset_type::texture) throw std::invalid_argument("GPU cache currently supports texture handles only");
   assets_.load_async(handle);
   if (std::find(pending_.begin(), pending_.end(), handle) == pending_.end()) pending_.push_back(handle);
}
void gpu_asset_cache::reload_changed(std::span<const std::string> paths) {
   assets_.reload_changed(paths);
   for (const auto& cached : records_) queue_upload(cached.handle);
}
gpu_asset_cache::record* gpu_asset_cache::find(asset_handle handle) noexcept {
   const auto found = std::find_if(records_.begin(), records_.end(), [handle](const record& value) { return value.handle == handle; });
   return found == records_.end() ? nullptr : &*found;
}
void gpu_asset_cache::process_uploads(gl_api& gl) {
   const auto current = std::this_thread::get_id();
   if (render_thread_ == std::thread::id{}) render_thread_ = current;
   if (render_thread_ != current) throw std::logic_error("GPU uploads must run on the render thread");
   assets_.poll_loads();
   std::vector<asset_handle> remaining;
   for (const auto handle : pending_) {
      if (assets_.state(handle) == asset_load_state::loading) {
         remaining.push_back(handle);
         continue;
      }
      if (assets_.state(handle) != asset_load_state::ready) continue;
      auto replacement = std::make_unique<texture_2d>(texture_2d::from_ptex(gl, assets_.bytes(handle)));
      const auto source = ptex::load(assets_.bytes(handle));
      std::size_t bytes = source.pixels.size();
      for (const auto& mip : source.mipmaps) bytes += mip.size();
      auto* existing = find(handle);
      const auto prior = existing == nullptr ? 0U : existing->bytes;
      if (bytes > texture_budget_ - texture_bytes_ + prior) throw std::runtime_error("GPU texture memory budget exceeded");
      texture_bytes_ = texture_bytes_ - prior + bytes;
      if (existing) { existing->texture = std::move(replacement); existing->bytes = bytes; }
      else records_.push_back({handle, std::move(replacement), bytes});
   }
   pending_ = std::move(remaining);
}
const texture_2d* gpu_asset_cache::texture(asset_handle handle) const {
   const auto found = std::find_if(records_.begin(), records_.end(), [handle](const record& value) { return value.handle == handle; });
   return found == records_.end() ? nullptr : found->texture.get();
}
gpu_asset_stats gpu_asset_cache::stats() const noexcept { return {texture_bytes_, texture_budget_, pending_.size()}; }
void gpu_asset_cache::set_texture_budget(std::size_t bytes) { if (bytes < texture_bytes_) throw std::invalid_argument("GPU budget is below current usage"); texture_budget_ = bytes; }
} // namespace phony
