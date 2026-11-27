
#ifndef PHONY_LUACONF_HPP

#define PHONY_LUACONF_HPP

#include <functional>
#include <memory>
#include <string>

#include <lua.hpp>

namespace phony {

class lua_config {
 public:
   lua_config(void);
   virtual ~lua_config(void);

   static std::shared_ptr<lua_config> from_file(const std::string& filename);

   int get_int(const std::string& name);
   double get_double(const std::string& name);
   bool get_bool(const std::string& name);
   std::string get_string(const std::string& name);

 private:
   template <typename T> T get_value(const std::string& name, const std::function<T()>& getter);

   lua_State* _state;
};

} // namespace phony

#endif // PHONY_LUACONF_HPP
