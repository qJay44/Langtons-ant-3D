#ifndef TEXT_H
#define TEXT_H

#include "font.h"
#include "core/vertex.h"

#define TEXT_MAX_LENGTH 1024u
#define TEXT_MAX_VERTICES (TEXT_MAX_LENGTH * 6u)

typedef struct {
  const Font* font;
  vec2s rectSize;
  vec3s color;
  vec3s colorOutline;
  VertexPT vertices[TEXT_MAX_VERTICES];
  size_t activeVertices;
} TextStream;

TextStream textStream_create(const Font* font);

void textStream_newFrame(TextStream* self);
void textStream_addText(TextStream* self, vec2s pos, const char* text);
void textStream_addTextFmt(TextStream* self, vec2s pos, const char* format, ...) __attribute__((format(printf, 3, 4)));

#endif

