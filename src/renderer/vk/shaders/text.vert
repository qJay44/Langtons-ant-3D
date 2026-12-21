#version 460 core

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec2 a_tex;

layout(location = 0) out vec2 v_uv;

layout(push_constant) uniform Constants {
  mat4 proj;
  vec4 color;
  vec4 colorOutline;
} push;

void main() {
  gl_Position = push.proj * vec4(a_pos, 1.f);
  v_uv = a_tex;
}

