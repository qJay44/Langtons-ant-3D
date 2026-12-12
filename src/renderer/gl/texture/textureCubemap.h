#ifndef TEXTURE_CUBEMAP_H
#define TEXTURE_CUBEMAP_H

#include "TextureDescriptor.h"
#include "core/image2D.h"

typedef GLuint TextureCubemap;

[[nodiscard]] TextureCubemap textureCubemap_createFromImage(const TextureDescriptor* desc, const image2D* img); // [img] only needs width, height and pixels
[[nodiscard]] TextureCubemap textureCubemap_createFromImagep(const TextureDescriptor* desc, const char* imgPath);
[[nodiscard]] TextureCubemap textureCubemap_createFromImagepf(const TextureDescriptor* desc, const char* imgPath, bool flipVertically);

void textureCubemap_bind(TextureCubemap self, u32 unit);
void textureCubemap_unbind();
void textureCubemap_delete(TextureCubemap* self);

static const TextureDescriptor textureCubemap_defaultDesc = {
  .target         = GL_TEXTURE_CUBE_MAP,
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

