
#include <phony/stdinc.hpp>

namespace phony {

landscape::landscape(const int w, const int h) {
   if (w <= 0 || h <= 0) {
      throw std::invalid_argument("landscape dimensions must be positive");
   }

   this->_width = w;
   this->_height = h;
   this->_map.resize(static_cast<std::size_t>(this->_width) *
                     static_cast<std::size_t>(this->_height));
   this->_step = 1;

   for (int x = 0; x < w; x++) {
      for (int y = 0; y < h; y++) {
         const float xx = static_cast<float>(x) / static_cast<float>(this->_width);
         const float yy = static_cast<float>(y) / static_cast<float>(this->_height);

         const auto index = static_cast<std::size_t>(x) +
                            (static_cast<std::size_t>(y) * static_cast<std::size_t>(w));
         _map[index] = perlin::perlin_2d(xx, yy, 6, 1.02f);
      }
   }
}

void landscape::set_colour(const int x, const int y) {
   glColor3f(1.0f, 0.0f, this->get_height(x, y));
}

void landscape::render(GLenum mode) {

   const float nHalfHeight = -(static_cast<float>(this->_height) / 2.0F);
   const float nHalfWidth = -(static_cast<float>(this->_width) / 2.0F);
   float xx = 0.0f, yy = 0.0f, zz = 0.0f;
   float heightFactor = 1.0f;

   glBegin(mode);

   for (int x = 0; x < (this->_width - this->_step); x += this->_step) {
      for (int y = 0; y < (this->_height - this->_step); y += this->_step) {

         xx = nHalfWidth + static_cast<float>(x);
         yy = this->get_height(x, y) * heightFactor;
         zz = nHalfHeight + static_cast<float>(y);

         this->set_colour(x, y);
         glVertex3f(xx, yy, zz);

         xx = nHalfWidth + static_cast<float>(x + this->_step);
         yy = this->get_height(x + this->_step, y) * heightFactor;
         zz = nHalfHeight + static_cast<float>(y);

         this->set_colour(x + this->_step, y);
         glVertex3f(xx, yy, zz);

         xx = nHalfWidth + static_cast<float>(x + this->_step);
         yy = this->get_height(x + this->_step, y + this->_step) * heightFactor;
         zz = nHalfHeight + static_cast<float>(y + this->_step);

         this->set_colour(x + this->_step, y + this->_step);
         glVertex3f(xx, yy, zz);

         xx = nHalfWidth + static_cast<float>(x);
         yy = this->get_height(x, y + this->_step) * heightFactor;
         zz = nHalfHeight + static_cast<float>(y + this->_step);

         this->set_colour(x, y + this->_step);
         glVertex3f(xx, yy, zz);
      }
   }

   glEnd();
}

} // namespace phony
