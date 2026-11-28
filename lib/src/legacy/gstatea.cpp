
#include <phony/stdinc.hpp>

namespace phony {

bool game_state_async::init(void) {

   // define the function to run
   _stop_source = std::stop_source{};
   const auto stop_token = _stop_source.get_token();

   // run the thread off here
   this->_updater =
       std::async(std::launch::async, [this, stop_token] { return update_internal(stop_token); });

   return true;
}

bool game_state_async::teardown(void) {
   _stop_source.request_stop();
   if (!_updater.valid()) {
      return true;
   }

   try {
      _updater.get();
      return true;
   } catch (...) {
      return false;
   }
}

bool game_state_async::update(unsigned int) {
   if (!_updater.valid()) {
      return false;
   }

   if (_updater.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
      return true;
   }

   return false;
}

} // namespace phony
