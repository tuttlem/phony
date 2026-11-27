
#ifndef PHONY_GSTATEA_HPP

#define PHONY_GSTATEA_HPP

#include <future>
#include <stop_token>

#include <phony/fwk/gstate.hpp>

namespace phony {

/** Defines an asynchronous game state */
class game_state_async : public game_state {
 public:
   bool init(void) override;
   bool teardown(void) override;

   bool update(unsigned int elapsed) override;

   virtual bool update_internal(std::stop_token stop_token) = 0;

 private:
   std::future<bool> _updater;
   std::stop_source _stop_source;
};

} // namespace phony

#endif // PHONY_GSTATEA_HPP
