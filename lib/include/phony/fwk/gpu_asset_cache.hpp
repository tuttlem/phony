#pragma once

#include <phony/fwk/asset_registry.hpp>
#include <phony/fwk/gpu_resources.hpp>

#include <memory>
#include <thread>
#include <vector>

namespace phony {

struct gpu_asset_stats { std::size_t texture_bytes{}; std::size_t texture_budget{}; std::size_t pending_uploads{}; };

// CPU decoding is performed by asset_registry. This cache deliberately creates
// and destroys GL objects only from process_uploads(), on one render thread.
class gpu_asset_cache {
 public:
   explicit gpu_asset_cache(asset_registry& assets, std::size_t texture_budget = 256U * 1024U * 1024U);
   void queue_upload(asset_handle handle);
   void reload_changed(std::span<const std::string> paths);
   void process_uploads(gl_api& gl);
   [[nodiscard]] const texture_2d* texture(asset_handle handle) const;
   [[nodiscard]] gpu_asset_stats stats() const noexcept;
   void set_texture_budget(std::size_t bytes);
 private:
   struct record { asset_handle handle; std::unique_ptr<texture_2d> texture; std::size_t bytes{}; };
   [[nodiscard]] record* find(asset_handle handle) noexcept;
   asset_registry& assets_;
   std::vector<asset_handle> pending_;
   std::vector<record> records_;
   std::thread::id render_thread_{};
   std::size_t texture_bytes_{};
   std::size_t texture_budget_{};
};

} // namespace phony
