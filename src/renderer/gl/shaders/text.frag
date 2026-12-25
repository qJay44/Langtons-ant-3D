#version 460 core

out vec4 FragColor;

in vec2 v_uv;

layout(binding = 0) uniform sampler2D u_texFontAtlas;

uniform vec3 u_color;
uniform vec3 u_colorOutline;

void main() {
  const float textThreshold = 0.5f; // basically a threshold where letter starts
  float outlineThreshold = 0.35f; // basically a threshold where outline starts, decrease to make thicker

  float sdf = texture(u_texFontAtlas, v_uv).r;
  float edgeSmoothing = clamp(fwidth(sdf), 0.001f, 0.15f);

  float textMask = smoothstep(textThreshold - edgeSmoothing, textThreshold + edgeSmoothing, sdf);
  float outlineMask = smoothstep(outlineThreshold - edgeSmoothing, outlineThreshold + edgeSmoothing, sdf);

  vec3 col = mix(u_colorOutline, u_color, textMask);

  FragColor = vec4(col, outlineMask);
}

