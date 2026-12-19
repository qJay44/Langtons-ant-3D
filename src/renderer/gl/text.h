#ifndef TEXT_H
#define TEXT_H

#include "core/font.h"
#include "shader.h"
#include "mesh/mesh.h"
#include "renderer/gl/texture/texture2D.h"

#define TEXT_MAX_LENGTH 256u
#define TEXT_MAX_VERTICES (TEXT_MAX_LENGTH * 6u)

typedef struct {
  const Font* font;
  vec2s rectSize;
  MeshArrays mesh;
  vec3s color;
  vec3s colorOutline;
  vec2s pos;
  Texture2D texAtlas; // Either create or copy handle. Making it as a pointer seems irrelevant?
} Text;

Text text_create(const Font* font, Texture2D atlasTexture, const char* text);

void text_setText(Text* self, const char* text);
void text_setTextFmt(Text* self, const char* format, ...) __attribute__((format(printf, 2, 3)));
void text_setTexti(Text* self, int num);
void text_setPosUnderOther(Text* self, const Text* other, vec2s offset);
void text_draw(Text* self, Shader* shader);
void text_delete(Text* self);

#endif

