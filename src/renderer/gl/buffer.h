#ifndef BUFFER_H
#define BUFFER_H

#include "glad/gl.h"

typedef struct {
  GLuint id;
  GLsizei size;
} BufferObject;

static inline void bufferObject_create(BufferObject* self, GLsizei size) {
  assert(!self->id && !self->size);

  glCreateBuffers(size, &self->id);
  self->size = size;
  LOG_DEBUGf("Created [%d] buffers for [%p]", self->size, self);
}

static inline void bufferObject_delete(BufferObject* self) {
  assert(self->id && self->size);

  glDeleteBuffers(self->size, &self->id);
  LOG_DEBUGf("Deleted [%d] buffers from [%p]", self->size, self);
  self->id = 0;
  self->size = 0;
}

#endif

