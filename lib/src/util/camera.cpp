
#include <phony/stdinc.hpp>

namespace phony {

constexpr float radians_per_degree = 3.14159265358979323846F / 180.0F;

const glm::vec3 camera::_view_initial(0.0f, 0.0f, -1.0f);
const glm::vec3 camera::_up_initial(0.0f, 1.0f, 0.0f);
const glm::vec3 camera::_right_initial(1.0f, 0.0f, 0.0);

camera::camera(void) {
   _position = glm::vec3(0.0f, 0.0f, 0.0f);
   _view_dir = _view_initial;
   _right_vector = _right_initial;
   _up_vector = _up_initial;

   _rotated_x = _rotated_y = _rotated_z = 0.0f;
}

// _positions the camera by transforming the scene
void camera::place(void) {
   glm::vec3 viewPoint = this->_position + this->_view_dir;

   // setup opengl with gluLookAt
   gluLookAt(_position[0], _position[1], _position[2], viewPoint[0], viewPoint[1], viewPoint[2],
             _up_vector[0], _up_vector[1], _up_vector[2]);
}

void camera::move(const glm::vec3& dir) {
   this->_position += dir;
}

void camera::move_to(const glm::vec3& pos) {
   this->_position = pos;
}

// x rotation
void camera::pitch(const float angle) {
   this->_rotated_x += angle;
   rebuild_orientation();
}

void camera::pitch_to(const float angle) {
   this->_rotated_x = angle;
   rebuild_orientation();
}

// y rotation
void camera::yaw(const float angle) {
   this->_rotated_y += angle;
   rebuild_orientation();
}

void camera::yaw_to(const float angle) {
   this->_rotated_y = angle;
   rebuild_orientation();
}

// z rotation
void camera::roll(const float angle) {
   this->_rotated_z += angle;
   rebuild_orientation();
}

void camera::roll_to(const float angle) {
   this->_rotated_z = angle;
   rebuild_orientation();
}

void camera::rebuild_orientation(void) {
   const float pitch_radians = _rotated_x * radians_per_degree;
   const float yaw_radians = _rotated_y * radians_per_degree;
   const float roll_radians = _rotated_z * radians_per_degree;

   _view_dir = glm::normalize(glm::vec3(-std::sin(yaw_radians) * std::cos(pitch_radians),
                                        std::sin(pitch_radians),
                                        -std::cos(yaw_radians) * std::cos(pitch_radians)));
   const glm::vec3 unrolled_right(std::cos(yaw_radians), 0.0F, -std::sin(yaw_radians));
   const glm::vec3 unrolled_up = glm::normalize(glm::cross(unrolled_right, _view_dir));

   _right_vector = glm::normalize(unrolled_right * std::cos(roll_radians) +
                                  unrolled_up * std::sin(roll_radians));
   _up_vector = glm::normalize(glm::cross(_right_vector, _view_dir));
}

// z movement
void camera::advance(float distance) {
   this->_position += this->_view_dir * distance;
}

// y movement
void camera::ascend(float distance) {
   this->_position += (this->_up_vector * distance);
}

// x movement
void camera::strafe(float distance) {
   this->_position += (this->_right_vector * distance);
}

void camera::print(void) {
   std::cout << "x: " << this->_rotated_x << ", y: " << this->_rotated_y
             << ", z: " << this->_rotated_z << std::endl;

   std::cout << "View: [ " << this->_view_dir[0] << ", " << this->_view_dir[1] << ", "
             << this->_view_dir[2] << std::endl;
   std::cout << "Up: [ " << this->_up_vector[0] << ", " << this->_up_vector[1] << ", "
             << this->_up_vector[2] << std::endl;
   std::cout << "Right: [ " << this->_right_vector[0] << ", " << this->_right_vector[1] << ", "
             << this->_right_vector[2] << std::endl;
}

} // namespace phony
