#pragma once

#include <cstddef>
#include <filesystem>
#include <span>
#include <vector>

namespace phony {

// PSND version 1 carries a validated WAV payload. The container lets runtime
// code reject authoring formats while retaining SDL_mixer's portable decoder.
struct psnd {
   std::vector<std::byte> wav;

   void save(const std::filesystem::path& path) const;
   [[nodiscard]] static psnd load(const std::filesystem::path& path);
   [[nodiscard]] static psnd load(std::span<const std::byte> bytes);
   [[nodiscard]] static psnd from_wav(const std::filesystem::path& path);
   void validate() const;
};

} // namespace phony
