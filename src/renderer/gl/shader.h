#ifndef SHADER_H
#define SHADER_H

#include "cglm/types.h"
#include "glad/gl.h"

typedef struct {
  GLint id;
  struct { char* key; GLint value; }* uniformMap;
} Shader;

[[nodiscard]]
Shader shader_create(const char* vsPath, const char* fsPath, const char* gsPath);

void shader_use(Shader* self);
void shader_setUniform1f(Shader* self, const char* name, float v);
void shader_setUniform1i(Shader* self, const char* name, int v);
void shader_setUniform1ui(Shader* self, const char* name, u32 v);
void shader_setUniform2f(Shader* self, const char* name, const vec2 v);
void shader_setUniform3f(Shader* self, const char* name, const vec3 v);
void shader_setUniform4f(Shader* self, const char* name, const vec4 v);
void shader_setUniformMat4f(Shader* self, const char* name, const mat4 v);
void shader_delete(Shader* self);

#endif

