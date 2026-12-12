#ifndef VAO_H
#define VAO_H

#include "glad/gl.h"

// Vertex Array Object
typedef struct {
  GLuint id;
  GLsizei size;
} VAO;

static inline void vao_create(VAO* self, GLsizei size) {
  assert(!self->id && !self->size);

  glCreateVertexArrays(size, &self->id);
  self->size = size;
  LOG_DEBUGf("Created [%d] VAOs for [%p]", self->size, self);
}

static inline void vao_delete(VAO* self) {
  assert(self->id && self->size);

  glDeleteVertexArrays(self->size, &self->id);
  LOG_DEBUGf("Deleted [%d] VAOs from [%p]", self->size, self);
  self->id = 0;
  self->size = 0;
}

#endif

