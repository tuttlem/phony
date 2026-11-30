
#ifndef PHONY_LUACONF_HPP

#define PHONY_LUACONF_HPP

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <lua.hpp>

namespace phony {

class lua_value;

class lua_config : public std::enable_shared_from_this<lua_config> {
 public:
   lua_config(void);
   virtual ~lua_config(void);

   static std::shared_ptr<lua_config> from_file(const std::string& filename);

   // Structured content access.  Values own an internal Lua registry reference,
   // so games never need to include or manipulate the Lua C API.
   [[nodiscard]] lua_value root() const;

   int get_int(const std::string& name);
   double get_double(const std::string& name);
   bool get_bool(const std::string& name);
   std::string get_string(const std::string& name);

 private:
   friend class lua_value;
   template <typename T> T get_value(const std::string& name, const std::function<T()>& getter);

   lua_State* _state;
};

class lua_value {
 public:
   lua_value(const lua_value&) = delete;
   lua_value(lua_value&& other) noexcept;
   lua_value& operator=(const lua_value&) = delete;
   lua_value& operator=(lua_value&& other) noexcept;
   ~lua_value();

   [[nodiscard]] bool is_nil() const;
   [[nodiscard]] bool is_table() const;
   [[nodiscard]] std::size_t size() const;
   [[nodiscard]] lua_value field(const std::string& name) const;
   [[nodiscard]] lua_value at(std::size_t index) const;
   [[nodiscard]] std::string string() const;
   [[nodiscard]] double number() const;
   [[nodiscard]] int integer() const;

 private:
   friend class lua_config;
   lua_value(std::shared_ptr<lua_config> config, int reference);
   std::shared_ptr<lua_config> config_;
   int reference_{};
};

} // namespace phony

#endif // PHONY_LUACONF_HPP
