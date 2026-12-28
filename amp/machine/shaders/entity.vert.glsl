#version 330 core

uniform mat4 view, proj;
uniform vec2 billboard_size;

layout(location = 0) in vec2 in_position;
layout(location = 1) in vec2 in_uv;
layout(location = 2) in vec3 in_position_instance;
layout(location = 3) in vec3 in_texture_tint_instance;

out vec2 uv;
out vec3 texture_tint;

void main()
{
  // Transform instance center into view space
  vec4 center = view * vec4(in_position_instance, 1.0);

  // Offset the vertex in view-space XY
  center.xy += in_position * billboard_size;

  uv = in_uv;
  texture_tint = in_texture_tint_instance;

  gl_Position = proj * center;
}