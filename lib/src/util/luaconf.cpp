
#include <phony/stdinc.hpp>

namespace phony {

lua_config::lua_config(void) : _state(luaL_newstate()) {
   luaL_openlibs(this->_state);
}

lua_config::~lua_config(void) {
   lua_close(this->_state);
}

std::shared_ptr<lua_config> lua_config::from_file(const std::string& filename) {
   auto config = std::make_shared<lua_config>();

   if ((luaL_dofile(config->_state, filename.c_str())) != 0) {
      throw std::runtime_error("Unable to open lua file " + filename);
   }

   return config;
}

template <typename T>
T lua_config::get_value(const std::string& name, const std::function<T()>& getter) {
   const auto items = strutil::split(name, '.');
   if (items.empty() ||
       std::any_of(items.begin(), items.end(), [](const auto& item) { return item.empty(); })) {
      throw std::invalid_argument("Invalid Lua configuration path: " + name);
   }

   const int stack_top = lua_gettop(this->_state);
   try {
      lua_getglobal(this->_state, items.front().c_str());

      for (std::size_t index = 1; index < items.size(); ++index) {
         if (!lua_istable(this->_state, -1)) {
            throw std::runtime_error("Lua configuration path is not a table: " + name);
         }
         lua_getfield(this->_state, -1, items[index].c_str());
      }

      T value = getter();
      lua_settop(this->_state, stack_top);
      return value;
   } catch (...) {
      lua_settop(this->_state, stack_top);
      throw;
   }
}

int lua_config::get_int(const std::string& name) {
   std::function<int()> fn = [&]() {
      if (!lua_isinteger(this->_state, -1)) {
         throw std::runtime_error("Lua configuration value is not an integer: " + name);
      }
      return static_cast<int>(lua_tointeger(this->_state, -1));
   };

   return get_value(name, fn);
}

double lua_config::get_double(const std::string& name) {
   std::function<double()> fn = [&]() {
      if (!lua_isnumber(this->_state, -1)) {
         throw std::runtime_error("Lua configuration value is not a number: " + name);
      }
      return static_cast<double>(lua_tonumber(this->_state, -1));
   };

   return get_value(name, fn);
}

bool lua_config::get_bool(const std::string& name) {
   std::function<bool()> fn = [&]() {
      if (!lua_isboolean(this->_state, -1)) {
         throw std::runtime_error("Lua configuration value is not a boolean: " + name);
      }
      return lua_toboolean(this->_state, -1) != 0;
   };

   return get_value(name, fn);
}

std::string lua_config::get_string(const std::string& name) {
   std::function<std::string()> fn = [&]() {
      if (lua_type(this->_state, -1) != LUA_TSTRING) {
         throw std::runtime_error("Lua configuration value is not a string: " + name);
      }
      return std::string(lua_tostring(this->_state, -1));
   };

   return get_value(name, fn);
}

} // namespace phony
