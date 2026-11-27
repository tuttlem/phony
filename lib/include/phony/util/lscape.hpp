
#ifndef PHONY_LSCAPE_HPP

#define PHONY_LSCAPE_HPP

#include <cstddef>
#include <vector>

#include <phony/gl.hpp>

namespace phony {

/*
 * Heightmap-based landscape
 */
class landscape {
 public:
   landscape(const int w, const int h);
   ~landscape(void) = default;

   void render_lines(void);
   void render_quads(void);

   float get_height(int x, int y) const;

 private:
   void set_colour(const int x, const int y);
   void render(GLenum mode);

 private:
   int _width, _height;     /* width and height of the map */
   int _step;               /* step to process the map at */
   std::vector<float> _map; /* the map data */
};

inline void landscape::render_lines(void) {
   this->render(GL_LINES);
}

inline void landscape::render_quads(void) {
   this->render(GL_QUADS);
}

inline float landscape::get_height(int x, int y) const {
   const int xx = ((x % this->_width) + this->_width) % this->_width;
   const int yy = ((y % this->_height) + this->_height) % this->_height;

   const auto index = static_cast<std::size_t>(xx) +
                      (static_cast<std::size_t>(yy) * static_cast<std::size_t>(_width));
   return _map[index] * 5.0f;
}

} // namespace phony

#endif // PHONY_LSPACE_HPP
