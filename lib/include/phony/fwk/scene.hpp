
#ifndef PHONY_SCENE_HPP

#define PHONY_SCENE_HPP

namespace phony {

/** Holds some scene helper functions */
class scene {
 public:
   static void resize_2d(int width, int height);
   static void resize_3d(int width, int height, float fovy = 45.0f, float zNear = 0.1f,
                         float zFar = 1000.0f);
};

} // namespace phony

#endif // PHONY_SCENE_HPP
