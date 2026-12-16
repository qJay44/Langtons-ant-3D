#version 460 core

const vec2 vertices[] = vec2[](
  vec2( 1,  1),
  vec2(-1,  1),
  vec2(-1, -1),
  vec2(-1, -1),
  vec2( 1, -1),
  vec2( 1,  1)
);

layout(location = 0) out vec3 v_rayDir;

layout(set = 0, binding = 0) readonly uniform GlobalBuffer {
  mat4 camInvPV;
  vec4 lightDir;
  vec4 lightColor;
  vec4 camPos;
  uint dimSize;
  uint enabledShadows;
} ubo_global;

void main() {
  vec2 ndc = vertices[gl_VertexIndex];
  vec4 worldPos = ubo_global.camInvPV * vec4(ndc, 1.f, 1.f);
  v_rayDir = worldPos.xyz / worldPos.w - ubo_global.camPos.xyz;

  gl_Position = vec4(ndc, 0.f, 1.f);
}

