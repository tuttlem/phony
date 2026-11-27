
#ifndef PHONY_TMGR_HPP

#define PHONY_TMGR_HPP

#include <map>
#include <memory>
#include <string>

#include <phony/gl.hpp>

#include <phony/fwk/mgrbase.hpp>

namespace phony {

class texture {
 public:
   texture(void);
   texture(const GLuint t);

   virtual ~texture(void);

   GLuint reference() const;

 private:
   GLuint _reference;
};

/** Centralises texture management for the application */
class texture_manager : public singleton_manager<texture_manager> {
 public:
   // Runtime texture loading accepts cooked PTEX only. Authoring formats are
   // intentionally decoded by phony-tools, never by a shipped game.
   bool load_ptex(const std::string& key, const std::string& filename);

   void use(const std::string& key);

   /** Removes and destroys all textures from the store */
   void clear(void);

 private:
   std::map<std::string, std::unique_ptr<texture>> _textures;
};

inline texture::texture(void) : _reference(0) {}
inline texture::texture(const GLuint t) : _reference(t) {}

inline GLuint texture::reference() const {
   return this->_reference;
}
} // namespace phony

#endif // PHONY_TMGR_HPP
