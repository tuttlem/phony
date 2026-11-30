
#include <phony/stdinc.hpp>

#include <filesystem>
#include <utility>

namespace phony {

lua_config::lua_config(void) : _state(luaL_newstate()) {
   luaL_openlibs(this->_state);
}

lua_config::~lua_config(void) {
   lua_close(this->_state);
}

std::shared_ptr<lua_config> lua_config::from_file(const std::string& filename) {
   auto config = std::make_shared<lua_config>();

   const auto directory = std::filesystem::path(filename).parent_path();
   lua_getglobal(config->_state, "package");
   lua_getfield(config->_state, -1, "path");
   const std::string existing_path = lua_tostring(config->_state, -1);
   lua_pop(config->_state, 1);
   const auto content_root = directory.parent_path();
   const std::string module_path = (directory / "?.lua").string() + ";" +
                                   (directory / "?" / "init.lua").string() + ";" +
                                   (content_root / "?.lua").string() + ";" +
                                   (content_root / "?" / "init.lua").string() + ";" + existing_path;
   lua_pushstring(config->_state, module_path.c_str());
   lua_setfield(config->_state, -2, "path");
   lua_pop(config->_state, 1);

   if (luaL_loadfile(config->_state, filename.c_str()) != LUA_OK ||
       lua_pcall(config->_state, 0, 1, 0) != LUA_OK) {
      const char* error = lua_tostring(config->_state, -1);
      throw std::runtime_error("Unable to load lua file " + filename + ": " + (error == nullptr ? "unknown Lua error" : error));
   }

   return config;
}

lua_value lua_config::root() const {
   lua_pushvalue(this->_state, -1);
   return lua_value(std::const_pointer_cast<lua_config>(this->shared_from_this()), luaL_ref(this->_state, LUA_REGISTRYINDEX));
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

lua_value::lua_value(std::shared_ptr<lua_config> config, const int reference)
    : config_(std::move(config)), reference_(reference) {}

lua_value::lua_value(lua_value&& other) noexcept
    : config_(std::move(other.config_)), reference_(std::exchange(other.reference_, LUA_NOREF)) {}

lua_value& lua_value::operator=(lua_value&& other) noexcept {
   if (this != &other) {
      if (this->reference_ != LUA_NOREF && this->config_ != nullptr) luaL_unref(this->config_->_state, LUA_REGISTRYINDEX, this->reference_);
      this->config_ = std::move(other.config_);
      this->reference_ = std::exchange(other.reference_, LUA_NOREF);
   }
   return *this;
}

lua_value::~lua_value() {
   if (this->reference_ != LUA_NOREF && this->config_ != nullptr) luaL_unref(this->config_->_state, LUA_REGISTRYINDEX, this->reference_);
}

bool lua_value::is_nil() const { auto* state = this->config_->_state; lua_rawgeti(state, LUA_REGISTRYINDEX, this->reference_); const bool result = lua_isnil(state, -1); lua_pop(state, 1); return result; }
bool lua_value::is_table() const { auto* state = this->config_->_state; lua_rawgeti(state, LUA_REGISTRYINDEX, this->reference_); const bool result = lua_istable(state, -1); lua_pop(state, 1); return result; }
std::size_t lua_value::size() const { auto* state = this->config_->_state; lua_rawgeti(state, LUA_REGISTRYINDEX, this->reference_); if (!lua_istable(state, -1)) { lua_pop(state, 1); throw std::runtime_error("Lua value is not a table"); } const auto result = static_cast<std::size_t>(lua_rawlen(state, -1)); lua_pop(state, 1); return result; }
lua_value lua_value::field(const std::string& name) const { auto* state = this->config_->_state; lua_rawgeti(state, LUA_REGISTRYINDEX, this->reference_); if (!lua_istable(state, -1)) { lua_pop(state, 1); throw std::runtime_error("Lua value is not a table"); } lua_getfield(state, -1, name.c_str()); const int reference = luaL_ref(state, LUA_REGISTRYINDEX); lua_pop(state, 1); return lua_value(this->config_, reference); }
lua_value lua_value::at(const std::size_t index) const { auto* state = this->config_->_state; lua_rawgeti(state, LUA_REGISTRYINDEX, this->reference_); if (!lua_istable(state, -1)) { lua_pop(state, 1); throw std::runtime_error("Lua value is not a table"); } lua_rawgeti(state, -1, static_cast<lua_Integer>(index + 1)); const int reference = luaL_ref(state, LUA_REGISTRYINDEX); lua_pop(state, 1); return lua_value(this->config_, reference); }
std::string lua_value::string() const { auto* state = this->config_->_state; lua_rawgeti(state, LUA_REGISTRYINDEX, this->reference_); if (lua_type(state, -1) != LUA_TSTRING) { lua_pop(state, 1); throw std::runtime_error("Lua value is not a string"); } std::string result{lua_tostring(state, -1)}; lua_pop(state, 1); return result; }
double lua_value::number() const { auto* state = this->config_->_state; lua_rawgeti(state, LUA_REGISTRYINDEX, this->reference_); if (!lua_isnumber(state, -1)) { lua_pop(state, 1); throw std::runtime_error("Lua value is not a number"); } const double result = lua_tonumber(state, -1); lua_pop(state, 1); return result; }
int lua_value::integer() const { auto* state = this->config_->_state; lua_rawgeti(state, LUA_REGISTRYINDEX, this->reference_); if (!lua_isinteger(state, -1)) { lua_pop(state, 1); throw std::runtime_error("Lua value is not an integer"); } const int result = static_cast<int>(lua_tointeger(state, -1)); lua_pop(state, 1); return result; }

} // namespace phony
