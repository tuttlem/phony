
#ifndef PHONY_TGA_HPP

#define PHONY_TGA_HPP

#include <fstream>
#include <memory>
#include <string>

#include <phony/gl.hpp>

namespace phony {

/** Helper for loading tga graphics files */
class tga {
 private:
   static void load_uncompressed(std::ifstream& f, std::shared_ptr<tga> t);
   static void load_compressed(std::ifstream& f, std::shared_ptr<tga> t);

 public:
   tga(void);
   virtual ~tga(void);

   static std::shared_ptr<tga> from_file(const std::string& filename);

   unsigned int bpp(void) const {
      return _bpp;
   }
   unsigned int width(void) const {
      return _width;
   }
   unsigned int height(void) const {
      return _height;
   }
   unsigned int image_size(void) const {
      return _image_size;
   }

   unsigned int bytes_per_pixel(void) const {
      return _bpp >> 3;
   }
   GLuint gl_type(void) const {
      return _gl_type;
   }

   // Colour art is decoded from sRGB by default; pass false for linear data
   // such as normal, mask, or lookup textures.
   GLuint make_texture(bool srgb = true) const;

 private:
   unsigned char _header[6];

   unsigned int _bpp, _width, _height;
   unsigned int _image_size;
   GLuint _gl_type;

   std::unique_ptr<unsigned char[]> _data;
};

} // namespace phony

#endif // PHONY_TGA_HPP
