#include "text_stream.h"

#include "cglm/struct/vec3.h"

TextStream textStream_create(const Font* font) {
  TextStream self = {
    .font = font,
    .color = glms_vec3_one(),
  };

  return self;
}

void textStream_newFrame(TextStream* self) {
  self->activeVertices = 0;
}

void textStream_addText(TextStream* self, vec2s pos, const char* text) {
  const size_t textLen = strlen(text);
  if (textLen > TEXT_MAX_LENGTH)
    LOG_ERRORf("TextStream length [%zu] exceeds limit [%u]", textLen, TEXT_MAX_LENGTH);

  float cursorX = 0.f;
  u32 activeVertices = 0;

  for (size_t i = 0; i < textLen; i++) {
    if (text[i] == '\0')
      break;

    FontGlyph g = self->font->glyphs[(int)text[i]];
    size_t triIdx = self->activeVertices + i * 6;
    assert(triIdx < TEXT_MAX_VERTICES);

    float x = pos.x + cursorX + g.bearingX;
    float y = pos.y + -(float)g.height + g.bearingY;
    float w = g.width;
    float h = g.height;

    self->vertices[triIdx + 0] = (VertexPT){{{x    , y + h, 0.f}}, {{g.uv0.x, g.uv0.y}}};
    self->vertices[triIdx + 1] = (VertexPT){{{x    , y    , 0.f}}, {{g.uv0.x, g.uv1.y}}};
    self->vertices[triIdx + 2] = (VertexPT){{{x + w, y    , 0.f}}, {{g.uv1.x, g.uv1.y}}};

    self->vertices[triIdx + 3] = (VertexPT){{{x    , y + h, 0.f}}, {{g.uv0.x, g.uv0.y}}};
    self->vertices[triIdx + 4] = (VertexPT){{{x + w, y    , 0.f}}, {{g.uv1.x, g.uv1.y}}};
    self->vertices[triIdx + 5] = (VertexPT){{{x + w, y + h, 0.f}}, {{g.uv1.x, g.uv0.y}}};

    cursorX += g.advance;
    self->rectSize.y = fmaxf(self->rectSize.y, h);
    activeVertices += 6;
  }

  self->rectSize.x = cursorX;
  self->activeVertices += activeVertices;
}

void textStream_addTextFmt(TextStream* self, vec2s pos, const char* format, ...) {
  char buf[TEXT_MAX_LENGTH + 1];

  va_list args;
  va_start(args, format);

  int result = vsnprintf(buf, sizeof(buf), format, args);

  va_end(args);

  if (result < 0)
    LOG_ERROR("Error formatting string");

  if ((size_t)result >= sizeof(buf))
    LOG_WARNINGf("TextStream is truncated (required [%d] bytes out of [%d])", result, TEXT_MAX_LENGTH);

  textStream_addText(self, pos, buf);
}

