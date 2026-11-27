#version 330 core
in vec3 v_normal; in vec2 v_uv; in vec3 v_world; uniform sampler2D u_texture;
uniform vec3 u_directional_direction,u_directional_colour;
uniform vec3 u_point_position,u_point_colour; uniform float u_point_range;
uniform vec3 u_spot_position,u_spot_direction,u_spot_colour; uniform float u_spot_inner_cos,u_spot_outer_cos,u_spot_range;
out vec4 colour;
void main(){vec3 n=normalize(v_normal);vec3 light=max(dot(n,normalize(u_directional_direction)),0.)*u_directional_colour;
vec3 point_vector=u_point_position-v_world;float point_distance=length(point_vector);light+=max(dot(n,normalize(point_vector)),0.)*u_point_colour*max(1.-point_distance/u_point_range,0.);
vec3 spot_vector=u_spot_position-v_world;float spot_distance=length(spot_vector);float cone=smoothstep(u_spot_outer_cos,u_spot_inner_cos,dot(normalize(-spot_vector),normalize(u_spot_direction)));light+=max(dot(n,normalize(spot_vector)),0.)*u_spot_colour*cone*max(1.-spot_distance/u_spot_range,0.);
colour=vec4(texture(u_texture,v_uv).rgb*(.18+light),1.);}
