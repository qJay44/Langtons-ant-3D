#ifndef MESH_H
#define MESH_H

#include "../vao.h"
#include "../buffer.h"
#include "../shader.h"
#include "vertex.h"

typedef struct {
  size_t count;
  VAO vao;
  BufferObject vbo;
} MeshArrays;

typedef struct {
  float* vertices;
  size_t verticesSize;
  VertexLayout layout;
} MeshData;

[[nodiscard]] MeshArrays meshArrays_create(const MeshData* data, GLenum usage);

void meshArrays_updateBufferVBO(MeshArrays* self, const MeshData* data, GLintptr offset);
void meshArrays_draw(MeshArrays* self, Shader* shader);
void meshArrays_delete(MeshArrays* self);

#endif
