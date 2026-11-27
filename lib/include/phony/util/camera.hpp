
#ifndef PHONY_CAMERA_HPP

#define PHONY_CAMERA_HPP

#include <glm/glm.hpp>

namespace phony {

class camera {
 private:
   glm::vec3 _view_dir, _right_vector, _up_vector, _position;

   float _rotated_x, _rotated_y, _rotated_z;

 public:
   camera(void);

   // _positions the camera by transforming the scene
   void place(void);

   void move(const glm::vec3& dir);
   void move_to(const glm::vec3& pos);

   // Rotations are specified in degrees.
   void pitch(float angle);
   void pitch_to(float angle);

   void yaw(float angle);
   void yaw_to(float angle);

   void roll(float angle);
   void roll_to(float angle);

   // z movement
   void advance(float distance);
   // y movement
   void ascend(float distance);
   // x movement
   void strafe(float distance);

   const glm::vec3& pos(void) const {
      return _position;
   }

   void print(void);

 private:
   void rebuild_orientation(void);

   static const glm::vec3 _view_initial;
   static const glm::vec3 _up_initial;
   static const glm::vec3 _right_initial;
};

} // namespace phony

#endif // PHONY_CAMERA_HPP
