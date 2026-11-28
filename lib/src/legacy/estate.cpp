
#include <phony/stdinc.hpp>

namespace phony {

error_state::error_state(const std::string& message) : _message(message) {}

bool error_state::update(unsigned int) {
   std::cerr << this->_message << std::endl;
   return false;
}

bool error_state::render(void) {
   std::cerr << this->_message << std::endl;
   return false;
}

} // namespace phony
