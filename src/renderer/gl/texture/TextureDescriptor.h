#ifndef TEXTURE_DESCRIPTOR_H
#define TEXTURE_DESCRIPTOR_H

#include "glad/gl.h"

// NOTE: Use GL_NEAREST for the integer samplers (isampler, usampler, etc.)
typedef struct {
  GLenum target;
  GLenum internalFormat;
  GLenum format;
  GLenum type;
  GLenum minFilter;
  GLenum magFilter;
  GLenum wrapS;
  GLenum wrapT;
  GLenum wrapR;
  bool genMipMap;
} TextureDescriptor;

#endif

