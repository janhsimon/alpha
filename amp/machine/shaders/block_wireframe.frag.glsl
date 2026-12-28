#version 330 core

in vec3 wireframe_color;
out vec4 out_color;

void main()
{
  out_color = vec4(wireframe_color, 1.0);
}