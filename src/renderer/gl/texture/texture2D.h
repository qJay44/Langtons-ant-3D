#ifndef TEXTURE_2D_H
#define TEXTURE_2D_H

#include "TextureDescriptor.h"
#include "core/image2D.h"

typedef GLuint Texture2D;

// [img] only needs width, height and pixels
[[nodiscard]] Texture2D texture2D_createFromMemory(const TextureDescriptor* desc, const image2D* img);
[[nodiscard]] Texture2D texture2D_createEmpty(const TextureDescriptor* desc, int width, int height);

void texture2D_delete(Texture2D* self);

static const TextureDescriptor texture2D_defaultDesc = {
  .target         = GL_TEXTURE_2D,
  .internalFormat = GL_RGB8,
  .format         = GL_RGB,
  .type           = GL_UNSIGNED_BYTE,
  .minFilter      = GL_LINEAR,
  .magFilter      = GL_LINEAR,
  .wrapS          = GL_CLAMP_TO_EDGE,
  .wrapT          = GL_CLAMP_TO_EDGE,
  .wrapR          = GL_CLAMP_TO_EDGE,
  .genMipMap      = false
};

#endif

