#include "text.h"

#include "core/vertex.h"
#include "cglm/struct/affine.h"
#include "cglm/struct/vec2.h"

Text text_create(const Font* font, Texture2D atlasTexture, const char* text) {
  Text self = {0};
  self.font = font;
  self.texAtlas = atlasTexture;
  self.color = glms_vec3_one();

  MeshData meshData = {0};
  meshData.verticesSize = sizeof(VertexPT) * TEXT_MAX_VERTICES;
  meshData.layout = PT_LAYOUT;
  self.mesh = meshArrays_create(&meshData, GL_DYNAMIC_DRAW);

  text_setText(&self, text);

  return self;
}

void text_setText(Text* self, const char* text) {
  const size_t textLen = strlen(text);
  if (textLen > TEXT_MAX_LENGTH)
    LOG_ERRORf("Text length [%zu] exceeds limit [%u]", textLen, TEXT_MAX_LENGTH);

  float cursorX = 0.f;

  MeshData meshData = {0};
  VertexPT vertices[TEXT_MAX_VERTICES];
  size_t verticesCount = 0;

  for (size_t i = 0; i < textLen; i++) {
    if (text[i] == '\0')
      break;

    FontGlyph g = self->font->glyphs[(int)text[i]];
    size_t triIdx = i * 6;

    float x = cursorX + g.bearingX;
    float y = -(float)g.height + g.bearingY;
    float w = g.width;
    float h = g.height;

    vertices[triIdx + 0] = (VertexPT){{{x    , y + h, 0.f}}, {{g.uv0.x, g.uv0.y}}};
    vertices[triIdx + 1] = (VertexPT){{{x    , y    , 0.f}}, {{g.uv0.x, g.uv1.y}}};
    vertices[triIdx + 2] = (VertexPT){{{x + w, y    , 0.f}}, {{g.uv1.x, g.uv1.y}}};

    vertices[triIdx + 3] = (VertexPT){{{x    , y + h, 0.f}}, {{g.uv0.x, g.uv0.y}}};
    vertices[triIdx + 4] = (VertexPT){{{x + w, y    , 0.f}}, {{g.uv1.x, g.uv1.y}}};
    vertices[triIdx + 5] = (VertexPT){{{x + w, y + h, 0.f}}, {{g.uv1.x, g.uv0.y}}};

    cursorX += g.advance;
    self->rectSize.y = fmaxf(self->rectSize.y, h);
    verticesCount += 6;
  }

  meshData.vertices = (float*)vertices;
  meshData.verticesSize = sizeof(VertexPT) * verticesCount;
  meshData.layout = PT_LAYOUT;

  self->rectSize.x = cursorX;
  meshArrays_updateBufferVBO(&self->mesh, &meshData, 0);
}

void text_setTextFmt(Text* self, const char* format, ...) {
  char buf[TEXT_MAX_LENGTH + 1];

  va_list args;
  va_start(args, format);

  int result = vsnprintf(buf, sizeof(buf), format, args);

  va_end(args);

  if (result < 0)
    LOG_ERROR("Error formatting string");

  if ((size_t)result >= sizeof(buf))
    LOG_WARNINGf("Text is truncated (required [%d] bytes out of [%d])", result, TEXT_MAX_LENGTH);

  text_setText(self, buf);
}

void text_setTexti(Text* self, int num) {
  text_setTextFmt(self, "%d", num);
}

void text_setPosUnderOther(Text* self, const Text* other, vec2s offset) {
  vec2s nextPos = {0};
  nextPos.x = other->pos.x;
  nextPos.y = other->pos.y - other->rectSize.y;
  nextPos = glms_vec2_add(nextPos, offset);

  self->pos = nextPos;
}

void text_draw(Text* self, Shader* shader) {
  mat4s model = glms_translate_make(vec3s_from_vec2s(self->pos));

  shader_setUniformMat4f(shader, "u_model", model.raw);
  shader_setUniform3f(shader, "u_color", self->color.raw);
  shader_setUniform3f(shader, "u_colorOutline", self->colorOutline.raw);
  glBindTextureUnit(0, self->texAtlas);

  meshArrays_draw(&self->mesh, shader);
}

void text_delete(Text* self) {
  meshArrays_delete(&self->mesh);
  LOG_DEBUGf("Deleted text of [%p]", self);
}

