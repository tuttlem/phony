
#ifndef PHONY_TEXT_HPP

#define PHONY_TEXT_HPP

#include <string>

#include <SDL_ttf.h>

#include <phony/util/rgba.hpp>

namespace phony {

class text {
 public:
   static bool init(const std::string& ttf_file, unsigned int size);
   static bool teardown(void);

   static void print(const float x, const float y, const rgba& col, const std::string& s);

 private:
   static TTF_Font* _font;
};

} // namespace phony

#endif // PHONY_TEXT_HPP
