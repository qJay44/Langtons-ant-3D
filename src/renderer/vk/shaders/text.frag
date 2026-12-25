#version 460 core

layout(location = 0) out vec4 FragColor;

layout(location = 0) in vec2 v_uv;

layout(push_constant) uniform Constants {
  mat4 proj;
  vec4 color;
  vec4 colorOutline;
} push;

layout(set = 0, binding = 0) uniform sampler2D u_texFontAtlas;

void main() {
  const float textThreshold = 0.5f; // basically a threshold where letter starts
  float outlineThreshold = 0.35f; // basically a threshold where outline starts, decrease to make thicker

  float sdf = texture(u_texFontAtlas, v_uv).r;
  float edgeSmoothing = clamp(fwidth(sdf), 0.001f, 0.15f);

  float textMask = smoothstep(textThreshold - edgeSmoothing, textThreshold + edgeSmoothing, sdf);
  float outlineMask = smoothstep(outlineThreshold - edgeSmoothing, outlineThreshold + edgeSmoothing, sdf);

  vec3 col = mix(push.colorOutline.rgb, push.color.rgb, textMask);
  col = pow(col, vec3(2.2f)); // Maybe make a UNORM surface format and apply gamma only in voxel shader

  FragColor = vec4(col, outlineMask);
}

