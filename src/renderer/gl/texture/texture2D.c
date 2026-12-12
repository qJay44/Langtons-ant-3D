#include "texture2D.h"

Texture2D texture2D_createFromMemory(const TextureDescriptor* desc, const image2D* img) {
  if (desc->target != GL_TEXTURE_2D)
    LOG_ERRORf("Got wrong target [%#x]", desc->target);

  Texture2D id = {0};
  glCreateTextures(desc->target, 1, &id);
  glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, desc->minFilter);
  glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, desc->magFilter);
  glTextureParameteri(id, GL_TEXTURE_WRAP_S, desc->wrapS);
  glTextureParameteri(id, GL_TEXTURE_WRAP_T, desc->wrapT);
  glTextureStorage2D(id, 1, desc->internalFormat, img->width, img->height);

  if (img->pixels)
    glTextureSubImage2D(id, 0, 0, 0, img->width, img->height, desc->format, desc->type, img->pixels);

  if (desc->genMipMap)
    glGenerateTextureMipmap(id);

  LOG_DEBUGf("Created 2D texture, size: [%dx%d]", img->width, img->height);

  return id;
}

Texture2D texture2D_createEmpty(const TextureDescriptor* desc, int width, int height) {
  image2D dummyImg = {0};
  dummyImg.width = width;
  dummyImg.height = height;

  return texture2D_createFromMemory(desc, &dummyImg);
}

void texture2D_delete(Texture2D* self) {
  assert(*self);
  glDeleteTextures(1, self);
  *self = 0;
  LOG_DEBUGf("Deleted 2D texture for [%p]", self);
}

