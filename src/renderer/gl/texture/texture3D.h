#ifndef TEXTURE_3D_H
#define TEXTURE_3D_H

#include "TextureDescriptor.h"

typedef GLuint Texture3D;

[[nodiscard]] Texture3D texture3D_createEmpty(const TextureDescriptor* desc, int width, int height, int depth);

void texture3D_delete(Texture3D* self);

static const TextureDescriptor texture3D_defaultDesc = {
  .target         = GL_TEXTURE_3D,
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

