#include <phony/asset_format/container.hpp>

#include <cstddef>
#include <cstdint>
#include <span>

// The reader must either produce a structurally valid container or reject the
// input with an exception. Type-specific fuzzing can layer on this stable,
// endian-aware framing corpus.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
   try {
      static_cast<void>(phony::asset_format::read_container(
          std::as_bytes(std::span{data, size})));
   } catch (...) {
   }
   return 0;
}
