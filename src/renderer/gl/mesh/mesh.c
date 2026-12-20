#include "mesh.h"

#include "../buffer.h"

static void linkAttributes(GLuint vao, const MeshData* data, size_t elementSize, GLuint locationBegin, GLuint binding) {
  size_t offset = 0;

  for (size_t i = 0; i < data->layout.count; i++) {
    VertexAttribute attr = data->layout.attribs[i];
    GLuint attribIdx = locationBegin + i;

    assert(attr.type == VertexAttributeType_Float);

    glEnableVertexArrayAttrib(vao, attribIdx);
    glVertexArrayAttribFormat(vao, attribIdx, attr.size, GL_FLOAT, GL_FALSE, offset);
    glVertexArrayAttribBinding(vao, attribIdx, binding);
    offset += attr.size * elementSize;
  }
}

// Maybe create a storage version (glNamedBufferStorage)
MeshArrays meshArrays_create(const MeshData* data, GLenum usage) {
  assert(data->layout.count);

  MeshArrays mesh = {0};
  mesh.count = data->verticesSize / sizeof(data->vertices[0]);

  vao_create(&mesh.vao, 1);
  bufferObject_create(&mesh.vbo, 1);

  glNamedBufferData(mesh.vbo.id, data->verticesSize, data->vertices, usage);
  glVertexArrayVertexBuffer(mesh.vao.id, 0, mesh.vbo.id, 0, data->layout.stride);
  linkAttributes(mesh.vao.id, data, sizeof(data->vertices[0]), 0, 0);

  LOG_DEBUGf("Created mesh with [%zu] vertices", mesh.count);

  return mesh;
}

void meshArrays_updateBufferVBO(MeshArrays* self, const MeshData* data, GLintptr offset) {
  glNamedBufferSubData(self->vbo.id, offset, data->verticesSize, data->vertices);
  self->count = data->verticesSize / data->layout.stride;
}

void meshArrays_draw(MeshArrays* self, Shader* shader) {
  glBindVertexArray(self->vao.id);
  shader_use(shader);
  glDrawArrays(GL_TRIANGLES, 0, self->count);
}

void meshArrays_delete(MeshArrays* self) {
  vao_delete(&self->vao);
  bufferObject_delete(&self->vbo);
  LOG_DEBUGf("Deleted mesh [%p]", self);
}

