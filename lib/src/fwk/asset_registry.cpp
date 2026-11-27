#include <phony/fwk/asset_registry.hpp>

#include <stdexcept>

namespace phony {
namespace {
std::string key(asset_type type, std::string_view path) { return std::to_string(static_cast<unsigned int>(type)) + ":" + std::string(path); }
}

asset_registry::asset_registry(asset_store& store, std::size_t cpu_budget) : store_(store), cpu_budget_(cpu_budget) {
   records_.push_back({"@placeholder/texture", asset_type::texture, asset_load_state::ready, {}, {}});
   records_.push_back({"@placeholder/mesh", asset_type::mesh, asset_load_state::ready, {}, {}});
   records_.push_back({"@placeholder/sound", asset_type::sound, asset_load_state::ready, {}, {}});
}
asset_handle asset_registry::request(asset_type type, std::string_view path) {
   if (!is_valid_asset_type(type)) throw std::invalid_argument("unknown asset type");
   const auto canonical = canonical_asset_path(path);
   const auto identity = key(type, canonical);
   if (const auto found = lookup_.find(identity); found != lookup_.end()) return {found->second, type};
   const auto index = static_cast<std::uint32_t>(records_.size());
   records_.push_back({canonical, type, asset_load_state::unloaded, {}, {}});
   lookup_.emplace(identity, index);
   return {index, type};
}
asset_handle asset_registry::placeholder(asset_type type) const noexcept {
   switch (type) {
   case asset_type::texture: return {1, type};
   case asset_type::mesh: return {2, type};
   case asset_type::sound: return {3, type};
   }
   return {};
}
asset_registry::record& asset_registry::get(asset_handle handle) {
   if (!handle || handle.index >= records_.size() || records_[handle.index].type != handle.type) throw std::out_of_range("invalid asset handle");
   return records_[handle.index];
}
const asset_registry::record& asset_registry::get(asset_handle handle) const { return const_cast<asset_registry*>(this)->get(handle); }
void asset_registry::load(asset_handle handle) {
   auto& value = get(handle);
   if (value.state == asset_load_state::ready) return;
   value.state = asset_load_state::loading;
   value.failure.clear();
   try {
      auto data = store_.read(value.path);
      if (data.size() > cpu_budget_ - cpu_bytes_ + value.bytes.size()) throw std::runtime_error("CPU asset memory budget exceeded");
      cpu_bytes_ -= value.bytes.size();
      cpu_bytes_ += data.size();
      value.bytes = std::move(data);
      value.state = asset_load_state::ready;
   } catch (const std::exception& error) {
      value.state = asset_load_state::failed;
      value.failure = error.what();
   }
}
void asset_registry::unload(asset_handle handle) { auto& value = get(handle); cpu_bytes_ -= value.bytes.size(); value.bytes.clear(); value.failure.clear(); value.state = asset_load_state::unloaded; }
void asset_registry::reload_changed(std::span<const std::string> paths) { for (const auto& path : paths) for (std::uint32_t index = 1; index < records_.size(); ++index) if (records_[index].path == path) { unload({index, records_[index].type}); load({index, records_[index].type}); } }
asset_load_state asset_registry::state(asset_handle handle) const { return get(handle).state; }
std::string_view asset_registry::failure(asset_handle handle) const { return get(handle).failure; }
std::span<const std::byte> asset_registry::bytes(asset_handle handle) const { return get(handle).bytes; }
asset_memory_stats asset_registry::memory() const noexcept { return {cpu_bytes_, cpu_budget_}; }
void asset_registry::set_cpu_budget(std::size_t bytes) { if (bytes < cpu_bytes_) throw std::invalid_argument("asset budget is below current usage"); cpu_budget_ = bytes; }
} // namespace phony
