#version 330 core

uniform sampler2D tex;

in vec2 uv;
in vec3 texture_tint;
out vec4 out_color;

void main()
{
  vec4 sample = texture(tex, uv);
  out_color = vec4(sample.rgb * texture_tint, sample.a);
}