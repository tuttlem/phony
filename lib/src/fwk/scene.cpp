
#include <phony/stdinc.hpp>

namespace phony {

void scene::resize_2d(int width, int height) {
   if (width <= 0 || height <= 0) {
      return;
   }

   // setup the projection matrix
   glMatrixMode(GL_PROJECTION);
   glLoadIdentity();
   glOrtho(0, width, height, 0, -1, 1);

   // reset the model view matrix
   glMatrixMode(GL_MODELVIEW);
   glLoadIdentity();
}

void scene::resize_3d(int width, int height, float fovy, float zNear, float zFar) {
   if (width <= 0 || height <= 0) {
      return;
   }

   // setup the projection matrix
   glMatrixMode(GL_PROJECTION);
   glLoadIdentity();
   glViewport(0, 0, width, height);
   gluPerspective(fovy, static_cast<double>(width) / static_cast<double>(height), zNear, zFar);

   // reset the model view matrix
   glMatrixMode(GL_MODELVIEW);
   glLoadIdentity();
}

} // namespace phony
