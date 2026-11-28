#include <phony/fwk/log.hpp>

#include <SDL.h>

#include <fstream>
#include <mutex>
#include <stdexcept>
#include <string>

namespace phony {
namespace {
std::mutex log_mutex;
std::ofstream log_file;
const char* level_name(log_level level) {
   switch (level) {
   case log_level::trace: return "trace"; case log_level::debug: return "debug";
   case log_level::info: return "info"; case log_level::warning: return "warning";
   case log_level::error: return "error"; case log_level::fatal: return "fatal";
   }
   return "unknown";
}
SDL_LogPriority sdl_level(log_level level) {
   if (level == log_level::fatal) return SDL_LOG_PRIORITY_CRITICAL;
   if (level == log_level::error) return SDL_LOG_PRIORITY_ERROR;
   if (level == log_level::warning) return SDL_LOG_PRIORITY_WARN;
   if (level == log_level::info) return SDL_LOG_PRIORITY_INFO;
   return SDL_LOG_PRIORITY_DEBUG;
}
} // namespace

logger& logger::instance() { static logger instance; return instance; }
void logger::set_file(const std::filesystem::path& path) {
   std::scoped_lock lock(log_mutex);
   log_file.close();
   log_file.open(path, std::ios::out | std::ios::app);
   if (!log_file) throw std::runtime_error("Unable to open log file: " + path.string());
}
void logger::write(log_level level, std::string_view category, std::string_view message,
                   const std::source_location& where) {
   const std::string line = "[" + std::string(level_name(level)) + "][" + std::string(category) + "] " +
                            std::string(message) + " (" + where.file_name() + ":" +
                            std::to_string(where.line()) + ")";
   std::scoped_lock lock(log_mutex);
   SDL_LogMessage(SDL_LOG_CATEGORY_APPLICATION, sdl_level(level), "%s", line.c_str());
   if (log_file) { log_file << line << '\n'; log_file.flush(); }
}
void assert_or_throw(bool condition, std::string_view expression, std::string_view message,
                     const std::source_location& where) {
   if (condition) return;
   const std::string detail = "Assertion failed: " + std::string(expression) + ": " + std::string(message);
   logger::instance().write(log_level::fatal, "assert", detail, where);
   throw std::logic_error(detail);
}
} // namespace phony
