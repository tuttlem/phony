
#include <phony/stdinc.hpp>

namespace phony {

tga::tga(void) {}

tga::~tga(void) {}

std::shared_ptr<tga> tga::from_file(const std::string& filename) {

   // open the tga file
   std::ifstream tgaFile(filename, std::ios::binary | std::ios::in);

   // check that the file opened
   if (!tgaFile.is_open()) {
      throw std::runtime_error("Unable to open the file " + filename);
   }

   constexpr std::array<unsigned char, 12> uncompressed_header = {0, 0, 2, 0, 0, 0,
                                                                  0, 0, 0, 0, 0, 0};
   constexpr std::array<unsigned char, 12> compressed_header = {0, 0, 10, 0, 0, 0,
                                                                0, 0, 0,  0, 0, 0};
   std::array<unsigned char, 12> header{};

   // read the header out
   tgaFile.read(reinterpret_cast<char*>(header.data()),
                static_cast<std::streamsize>(header.size()));

   if (!tgaFile) {
      throw std::runtime_error("TGA header not long enough");
   }

   std::shared_ptr<tga> t = std::make_shared<tga>();

   // read out the rest of the header
   tgaFile.read(reinterpret_cast<char*>(t->_header),
                static_cast<std::streamsize>(std::size(t->_header)));

   if (!tgaFile) {
      throw std::runtime_error("TGA header not long enough");
   }

   t->_width = static_cast<unsigned int>(t->_header[1]) * 256U + t->_header[0];
   t->_height = static_cast<unsigned int>(t->_header[3]) * 256U + t->_header[2];
   t->_bpp = t->_header[4];

   if (t->_width <= 0 || t->_height <= 0 || (t->_bpp != 24 && t->_bpp != 32)) {
      throw std::runtime_error("TGA attributes are not valid");
   }
   if ((t->_header[5] & 0x30U) != 0U) {
      throw std::runtime_error("Only bottom-left-origin TGA files are supported");
   }

   if (t->_bpp == 24) {
      t->_gl_type = GL_BGR;
   } else {
      t->_gl_type = GL_BGRA;
   }

   const std::size_t bytes_per_pixel = t->bytes_per_pixel();
   const std::size_t pixel_count =
       static_cast<std::size_t>(t->_width) * static_cast<std::size_t>(t->_height);
   if (pixel_count > std::numeric_limits<std::size_t>::max() / bytes_per_pixel ||
       pixel_count * bytes_per_pixel > std::numeric_limits<unsigned int>::max()) {
      throw std::runtime_error("TGA image is too large");
   }
   t->_image_size = static_cast<unsigned int>(pixel_count * bytes_per_pixel);
   t->_data = std::make_unique<unsigned char[]>(t->_image_size);

   // check if it's an uncompressed or compressed tga
   if (header == uncompressed_header) {
      tga::load_uncompressed(tgaFile, t);
   } else if (header == compressed_header) {
      tga::load_compressed(tgaFile, t);
   } else {
      throw std::runtime_error("An invalid TGA header was encountered");
   }

   // close the file
   tgaFile.close();

   return t;
}

void tga::load_uncompressed(std::ifstream& f, std::shared_ptr<tga> t) {

   // read the image data now
   f.read(reinterpret_cast<char*>(t->_data.get()), static_cast<std::streamsize>(t->_image_size));

   if (!f) {
      throw std::runtime_error("Not enough TGA data was available");
   }
}

void tga::load_compressed(std::ifstream& f, std::shared_ptr<tga> t) {

   std::size_t current_byte = 0;
   std::array<unsigned char, 4> colour_buffer{};

   while (current_byte < t->_image_size) {
      unsigned char chunkHeader = 0;

      f.read(reinterpret_cast<char*>(&chunkHeader), sizeof(chunkHeader));
      if (!f) {
         throw std::runtime_error("Not enough TGA RLE data was available");
      }

      const std::size_t pixel_count = static_cast<std::size_t>(chunkHeader & 0x7FU) + 1U;
      const std::size_t bytes = pixel_count * t->bytes_per_pixel();
      if (bytes > static_cast<std::size_t>(t->_image_size) - current_byte) {
         throw std::runtime_error("TGA RLE packet exceeds image size");
      }

      if (chunkHeader < 128) {
         f.read(reinterpret_cast<char*>(t->_data.get() + current_byte),
                static_cast<std::streamsize>(bytes));
         if (!f) {
            throw std::runtime_error("Not enough TGA RLE data was available");
         }
         current_byte += bytes;
      } else {
         f.read(reinterpret_cast<char*>(colour_buffer.data()),
                static_cast<std::streamsize>(t->bytes_per_pixel()));
         if (!f) {
            throw std::runtime_error("Not enough TGA RLE data was available");
         }
         for (std::size_t index = 0; index < pixel_count; ++index) {
            std::copy_n(colour_buffer.begin(), t->bytes_per_pixel(), t->_data.get() + current_byte);
            current_byte += t->bytes_per_pixel();
         }
      }
   }
}

GLuint tga::make_texture(bool srgb) const {

   GLuint textureId = 0;
   glGenTextures(1, &textureId);
   if (textureId == 0) {
      throw std::runtime_error("Unable to create OpenGL texture");
   }

   glBindTexture(GL_TEXTURE_2D, textureId);
   GLint unpack_alignment = 0;
   glGetIntegerv(GL_UNPACK_ALIGNMENT, &unpack_alignment);
   glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
   const auto internal_format = srgb ? (this->_bpp == 32U ? GL_SRGB8_ALPHA8 : GL_SRGB8)
                                     : (this->_bpp == 32U ? GL_RGBA8 : GL_RGB8);
   glTexImage2D(GL_TEXTURE_2D, 0, internal_format,
                static_cast<GLsizei>(this->_width), static_cast<GLsizei>(this->_height), 0,
                this->_gl_type, GL_UNSIGNED_BYTE, this->_data.get());
   glPixelStorei(GL_UNPACK_ALIGNMENT, unpack_alignment);

   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

   return textureId;
}
} // namespace phony
