#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
uniform mat4 u_model;
layout(std140) uniform frame_data { mat4 u_view_projection; };
out vec3 v_normal;
out vec2 v_uv;
out vec3 v_world;
void main() {
  v_normal = mat3(transpose(inverse(u_model))) * normal;
  v_uv = uv;
  vec4 world = u_model * vec4(position, 1.0);
  v_world = world.xyz;
  gl_Position = u_view_projection * world;
}
