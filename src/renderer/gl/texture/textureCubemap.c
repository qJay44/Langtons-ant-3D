#include "textureCubemap.h"

static TextureCubemap onInit(const TextureDescriptor* desc) {
  TextureCubemap id = {0};
  glCreateTextures(desc->target, 1, &id);
  glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, desc->minFilter);
  glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, desc->magFilter);
  glTextureParameteri(id, GL_TEXTURE_WRAP_S, desc->wrapS);
  glTextureParameteri(id, GL_TEXTURE_WRAP_T, desc->wrapT);
  glTextureParameteri(id, GL_TEXTURE_WRAP_R, desc->wrapR);

  return id;
}

TextureCubemap textureCubemap_createFromImage(const TextureDescriptor* desc, const image2D* img) {
  if (desc->target != GL_TEXTURE_CUBE_MAP)
    LOG_ERRORf("Got wrong target [%#x]", desc->target);

  TextureCubemap id = onInit(desc);

  //     +Y
  //  -X +Z +X -Z
  //     -Y
  static const int skipCols[6] = {2, 0, 1, 1, 1, 3};
  static const int skipRows[6] = {1, 1, 0, 2, 1, 1};

  int faceSize = img->width / 4;
  glPixelStorei(GL_UNPACK_ROW_LENGTH, img->width);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, img->width);
  glTextureStorage2D(id, 1, desc->internalFormat, faceSize, faceSize);

  for (int i = 0; i < 6; i++) {
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, faceSize * skipCols[i]);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, faceSize * skipRows[i]);
    glTextureSubImage3D(id, 0, 0, 0, i, faceSize, faceSize, 1, desc->format, desc->type, img->pixels);
  }

  if (desc->genMipMap)
    glGenerateTextureMipmap(id);

  glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
  glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
  glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);

  LOG_DEBUGf("Created cubemap texture, face size: [%dx%d]", faceSize, faceSize);

  return id;
}

TextureCubemap textureCubemap_createFromImagep(const TextureDescriptor* desc, const char* imgPath) {
  return textureCubemap_createFromImagepf(desc, imgPath, false);
}

TextureCubemap textureCubemap_createFromImagepf(const TextureDescriptor* desc, const char* imgPath, bool flipVertically) {
  image2D img = image2D_load(imgPath, flipVertically);
  return textureCubemap_createFromImage(desc, &img);
}

void textureCubemap_delete(TextureCubemap* self) {
  assert(*self);
  glDeleteTextures(1, self);
  *self = 0;
  LOG_DEBUGf("Deleted cubemap texture for [%p]", self);
}

