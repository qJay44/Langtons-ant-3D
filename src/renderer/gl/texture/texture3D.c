#include "texture3D.h"

Texture3D texture3D_createEmpty(const TextureDescriptor* desc, int width, int height, int depth) {
  if (desc->target != GL_TEXTURE_3D)
    LOG_ERRORf("Got wrong target [%#x]", desc->target);

  Texture3D id;
  glCreateTextures(desc->target, 1, &id);
  glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, desc->minFilter);
  glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, desc->magFilter);
  glTextureParameteri(id, GL_TEXTURE_WRAP_S, desc->wrapS);
  glTextureParameteri(id, GL_TEXTURE_WRAP_T, desc->wrapT);
  glTextureParameteri(id, GL_TEXTURE_WRAP_R, desc->wrapR);
  glTextureStorage3D(id, 1, desc->internalFormat, width, height, depth);

  LOG_DEBUGf("Created 3D texture, size: [%dx%dx%d]", width, height, depth);

  return id;
}

void texture3D_delete(Texture3D* self) {
  assert(*self);
  glDeleteTextures(1, self);
  *self = 0;
  LOG_DEBUGf("Deleted 3D texture for [%p]", self);
}

