
#ifndef PHONY_TIMER_HPP

#define PHONY_TIMER_HPP

#include <chrono>
#include <limits>

namespace phony {

using clock = std::chrono::steady_clock;
using milliseconds = std::chrono::milliseconds;

class timer {
 public:
   timer(void);

   /** Retrieves the elapsed milliseconds */
   unsigned int elapsed(void);
   void reset(void);

 private:
   clock::time_point _last;
};

inline timer::timer(void) : _last(clock::now()) {}

inline unsigned int timer::elapsed(void) {
   // get the time now
   const auto current = clock::now();

   // calculate the elapsed difference
   const auto diff = std::chrono::duration_cast<milliseconds>(current - _last).count();

   // new last is now current
   _last = current;

   if (diff <= 0) {
      return 0;
   }
   if (static_cast<unsigned long long>(diff) > std::numeric_limits<unsigned int>::max()) {
      return std::numeric_limits<unsigned int>::max();
   }
   return static_cast<unsigned int>(diff);
}

inline void timer::reset(void) {
   _last = clock::now();
}

} // namespace phony

#endif // PHONY_TIMER_HPP
