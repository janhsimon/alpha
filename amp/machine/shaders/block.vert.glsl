#version 330 core

uniform mat4 viewproj;

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;
layout(location = 3) in vec3 in_wireframe_color;
layout(location = 4) in vec3 in_texture_tint;

out vec3 normal;
out vec2 uv;
out vec3 wireframe_color;
out vec3 texture_tint;

void main()
{
  normal = in_normal;
  uv = in_uv;
  wireframe_color = in_wireframe_color;
  texture_tint = in_texture_tint;

  gl_Position = viewproj * vec4(in_position, 1);
}