#pragma once

#include <phony/fwk/assets.hpp>

#include <span>
#include <string>
#include <future>
#include <unordered_map>

namespace phony {

enum class asset_load_state { unloaded, loading, ready, failed };

struct asset_handle {
   std::uint32_t index{};
   asset_type type{};
   [[nodiscard]] explicit operator bool() const noexcept { return index != 0; }
   friend bool operator==(const asset_handle&, const asset_handle&) = default;
};

struct asset_memory_stats { std::size_t cpu_bytes{}; std::size_t cpu_budget{}; };

class asset_registry {
 public:
   explicit asset_registry(asset_store& store, std::size_t cpu_budget = 64U * 1024U * 1024U);
   [[nodiscard]] asset_handle request(asset_type type, std::string_view path);
   [[nodiscard]] asset_handle placeholder(asset_type type) const noexcept;
   void load(asset_handle handle);
   // Starts filesystem/VFS read and native-container validation off-thread.
   // Call poll_loads from the owner thread to commit completed results.
   void load_async(asset_handle handle);
   void poll_loads();
   void unload(asset_handle handle);
   void reload_changed(std::span<const std::string> paths);
   [[nodiscard]] asset_load_state state(asset_handle handle) const;
   [[nodiscard]] std::string_view failure(asset_handle handle) const;
   [[nodiscard]] std::span<const std::byte> bytes(asset_handle handle) const;
   [[nodiscard]] asset_memory_stats memory() const noexcept;
   void set_cpu_budget(std::size_t bytes);
 private:
   struct load_result {
      std::vector<std::byte> bytes;
      std::string failure;
   };
   struct record {
      std::string path;
      asset_type type{};
      asset_load_state state{asset_load_state::unloaded};
      std::vector<std::byte> bytes;
      std::string failure;
      std::future<load_result> pending;
   };
   [[nodiscard]] record& get(asset_handle handle);
   [[nodiscard]] const record& get(asset_handle handle) const;
   asset_store& store_;
   std::vector<record> records_;
   std::unordered_map<std::string, std::uint32_t> lookup_;
   std::size_t cpu_bytes_{};
   std::size_t cpu_budget_{};
};

} // namespace phony
