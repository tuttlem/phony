#pragma once

#include <filesystem>
#include <source_location>
#include <string_view>

namespace phony {

enum class log_level { trace, debug, info, warning, error, fatal };

class logger {
 public:
   static logger& instance();
   void set_file(const std::filesystem::path& path);
   void write(log_level level, std::string_view category, std::string_view message,
              const std::source_location& where = std::source_location::current());
 private:
   logger() = default;
};

void assert_or_throw(bool condition, std::string_view expression, std::string_view message,
                     const std::source_location& where = std::source_location::current());

} // namespace phony

#define PHONY_ASSERT(condition, message) \
   ::phony::assert_or_throw((condition), #condition, (message), std::source_location::current())
