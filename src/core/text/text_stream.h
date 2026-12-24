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

#if defined(__clang__)
  #define PRINTF_FMT(fmt_idx, arg_idx) __attribute__((format(printf, fmt_idx, arg_idx)))
#elif defined(__MINGW32__) || defined(__MINGW64__)
  #define PRINTF_FMT(fmt_idx, arg_idx) __attribute__((format(gnu_printf, fmt_idx, arg_idx)))
#elif defined(__GNUC__) || defined(__clang__)
  #define PRINTF_FMT(fmt_idx, arg_idx) __attribute__((format(printf, fmt_idx, arg_idx)))
#else
  #define PRINTF_FMT(fmt_idx, arg_idx)
#endif

void textStream_newFrame(TextStream* self);
void textStream_addText(TextStream* self, vec2s pos, const char* text);
void textStream_addTextFmt(TextStream* self, vec2s pos, const char* format, ...) PRINTF_FMT(3, 4);

#undef PRINTF_FMT

#endif

