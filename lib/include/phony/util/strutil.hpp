
#ifndef PHONY_STRUTIL_HPP

#define PHONY_STRUTIL_HPP

#include <string>
#include <vector>

namespace phony {

class strutil {
 public:
   static std::vector<std::string> split(const std::string& source, const char delim);
};

} // namespace phony

#endif // PHONY_STRUTIL_HPP
