#pragma once

#include <string_view>

namespace phony::stock_shaders {

inline constexpr std::string_view mesh_vertex = R"(#version 330 core
layout(location=0) in vec3 position; layout(location=1) in vec3 normal; layout(location=2) in vec2 uv;
uniform mat4 u_model; uniform mat4 u_view_projection; out vec3 v_normal; out vec2 v_uv; out vec3 v_world;
void main(){ vec4 world=u_model*vec4(position,1); v_normal=mat3(transpose(inverse(u_model)))*normal; v_uv=uv; v_world=world.xyz; gl_Position=u_view_projection*world; })";
inline constexpr std::string_view lit_fragment = R"(#version 330 core
in vec3 v_normal; in vec2 v_uv; in vec3 v_world; uniform sampler2D u_texture;
uniform vec3 u_directional_direction,u_directional_colour;
uniform vec3 u_point_position,u_point_colour; uniform float u_point_range;
uniform vec3 u_spot_position,u_spot_direction,u_spot_colour; uniform float u_spot_inner_cos,u_spot_outer_cos,u_spot_range;
out vec4 colour;
void main(){vec3 n=normalize(v_normal);vec3 light=max(dot(n,normalize(u_directional_direction)),0.)*u_directional_colour;
vec3 point_vector=u_point_position-v_world;float point_distance=length(point_vector);light+=max(dot(n,normalize(point_vector)),0.)*u_point_colour*max(1.-point_distance/u_point_range,0.);
vec3 spot_vector=u_spot_position-v_world;float spot_distance=length(spot_vector);float cone=smoothstep(u_spot_outer_cos,u_spot_inner_cos,dot(normalize(-spot_vector),normalize(u_spot_direction)));light+=max(dot(n,normalize(spot_vector)),0.)*u_spot_colour*cone*max(1.-spot_distance/u_spot_range,0.);
colour=vec4(texture(u_texture,v_uv).rgb*(.18+light),1.);})";
inline constexpr std::string_view unlit_fragment = R"(#version 330 core
in vec2 v_uv; uniform sampler2D u_texture; uniform vec4 u_tint; out vec4 colour;
void main(){colour=texture(u_texture,v_uv)*u_tint;})";
inline constexpr std::string_view sprite_vertex = R"(#version 330 core
layout(location=0) in vec3 position; layout(location=1) in vec2 uv; layout(location=2) in vec4 tint;
uniform mat4 u_projection; out vec2 v_uv; out vec4 v_tint;
void main(){v_uv=uv;v_tint=tint;gl_Position=u_projection*vec4(position,1);})";
inline constexpr std::string_view sprite_fragment = R"(#version 330 core
in vec2 v_uv; in vec4 v_tint; uniform sampler2D u_texture; out vec4 colour;
void main(){colour=texture(u_texture,v_uv)*v_tint;})";
inline constexpr std::string_view sdf_text_fragment = R"(#version 330 core
in vec2 v_uv; in vec4 v_tint; uniform sampler2D u_texture; out vec4 colour;
void main(){float distance=texture(u_texture,v_uv).a;float alpha=smoothstep(.45,.55,distance);colour=vec4(v_tint.rgb*alpha,v_tint.a*alpha);})";
inline constexpr std::string_view particle_vertex = sprite_vertex;
inline constexpr std::string_view particle_fragment = sprite_fragment;
inline constexpr std::string_view blit_vertex = R"(#version 330 core
layout(location=0) in vec3 position; layout(location=2) in vec2 uv; out vec2 v_uv;
void main(){v_uv=uv;gl_Position=vec4(position,1);})";
inline constexpr std::string_view blit_fragment = R"(#version 330 core
in vec2 v_uv; uniform sampler2D u_scene; out vec4 colour;
void main(){colour=texture(u_scene,v_uv);})";
inline constexpr std::string_view tonemap_fragment = R"(#version 330 core
in vec2 v_uv; uniform sampler2D u_scene; uniform float u_exposure; out vec4 colour;
void main(){vec3 linear=texture(u_scene,v_uv).rgb;colour=vec4(vec3(1.0)-exp(-linear*u_exposure),1.0);})";
inline constexpr std::string_view presentation_fragment = R"(#version 330 core
in vec2 v_uv; uniform sampler2D u_scene; uniform float u_time,u_exposure,u_vignette,u_grain,u_scanline,u_pixel_size,u_crt_curvature,u_crt_chromatic; out vec4 colour;
float hash(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}
void main(){vec2 centered=v_uv*2.-1.;centered*=1.+dot(centered,centered)*u_crt_curvature;vec2 uv=centered*.5+.5;if(any(lessThan(uv,vec2(0)))||any(greaterThan(uv,vec2(1)))){colour=vec4(0,0,0,1);return;}if(u_pixel_size>1.)uv=floor(uv*u_pixel_size)/u_pixel_size;float shift=u_crt_chromatic/800.;vec3 c=vec3(texture(u_scene,uv+vec2(shift,0)).r,texture(u_scene,uv).g,texture(u_scene,uv-vec2(shift,0)).b);c=vec3(1.)-exp(-c*u_exposure);float edge=length(uv-.5)*1.4142;c*=1.-clamp(edge*u_vignette,0.,1.);c+=(hash(uv+u_time)-.5)*u_grain;c*=1.-u_scanline*(.5+.5*sin(uv.y*1000.));colour=vec4(c,1.);})";

} // namespace phony::stock_shaders
