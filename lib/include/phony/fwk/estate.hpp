
#ifndef PHONY_ESTATE_HPP

#define PHONY_ESTATE_HPP

#include <string>

#include <phony/fwk/gstate.hpp>

namespace phony {

class error_state : public game_state {
 public:
   error_state(const std::string& message);

   bool update(unsigned int elapsed) override;
   bool render(void) override;

 private:
   std::string _message;
};

} // namespace phony

#endif // PHONY_ESTATE_HPP
