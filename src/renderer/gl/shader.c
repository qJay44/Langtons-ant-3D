#include "shader.h"

#include <stb/stb_ds.h>

const char* shadersHomePath = "src/renderer/gl/shaders";

static void printError(const char* title, const char* file, const char* msg) {
  static const char* RED = "\033[1;31m";
  static const char* RESET = "\033[0m";

  printf("\n===== %s [%s%s%s] =====\n\n%s\n", title, RED, file, RESET, msg);
  int hlen = snprintf(NULL, 0, "===== %s [%s] =====", title, file);

  // Link error log doesn't provide newline at the end
  if (file[0] == 'x')
    printf("\n");

  for (int i = 0; i < hlen; i++)
    putchar('=');
  printf("\n\n");

  exit(EXIT_FAILURE);
}

static GLuint load(const char* relativePath, int type) {
  char fullPath[256];
  snprintf(fullPath, sizeof(fullPath), "%s/%s", shadersHomePath, relativePath);

  char* shaderStr = readFile(fullPath);
  GLuint shaderId = glCreateShader(type);

  glShaderSource(shaderId, 1, (const char**)&shaderStr, NULL);

  free(shaderStr);
  return shaderId;
}

static GLint compile(const char* path, int type) {
  assert(shadersHomePath);
  GLint shaderId = load(path, type);

  GLint hasCompiled;
  char infoLog[1024];

  glCompileShader(shaderId);
  glGetShaderiv(shaderId, GL_COMPILE_STATUS, &hasCompiled);

  // if GL_FALSE
  if (!hasCompiled) {
    glGetShaderInfoLog(shaderId, 1024, NULL, infoLog);
    printError("Shader compilation error", path, infoLog);
  }

  return shaderId;
}

static void link(GLuint program) {
  GLint hasLinked;
  char infoLog[1024];

  glLinkProgram(program);
  glGetProgramiv(program, GL_LINK_STATUS, &hasLinked);

  // if GL_FALSE
  if (!hasLinked) {
    glGetProgramInfoLog(program, 1024, NULL, infoLog);
    printError("Shader link error", "x", infoLog);
  }
}

static GLint getUniformLoc(Shader* self, const char* name) {
  ptrdiff_t idx = shgeti(self->uniformMap, name);
  GLint res = -1;

  if (idx == -1) {
    res = glGetUniformLocation(self->id, name);;
    shput(self->uniformMap, name, res);
  } else {
    assert(self->uniformMap);
    res = self->uniformMap[idx].value;
  }

  return res;
}

Shader shader_create(const char* vsPath, const char* fsPath, const char* gsPath) {
  Shader shader;
  shader.id = glCreateProgram();
  shader.uniformMap = NULL;

  GLint shaders[3];
  u8 idx = 0;

  shaders[idx++] = compile(vsPath, GL_VERTEX_SHADER);
  shaders[idx++] = compile(fsPath, GL_FRAGMENT_SHADER);

  if (gsPath)
    shaders[idx++] = compile(gsPath, GL_GEOMETRY_SHADER);

  for (u8 i = 0; i < idx; i++)
    glAttachShader(shader.id, shaders[i]);

  link(shader.id);

  for (u8 i = 0; i < idx; i++)
    glDeleteShader(shaders[i]);

  return shader;
}

void shader_use(Shader* self) {
  glUseProgram(self->id);
}

void shader_setUniform1f(Shader* self, const char* name, float v) {
  glProgramUniform1f(self->id, getUniformLoc(self, name), v);
}

void shader_setUniform1i(Shader* self, const char* name, int v) {
  glProgramUniform1i(self->id, getUniformLoc(self, name), v);
}

void shader_setUniform1ui(Shader* self, const char* name, u32 v) {
  glProgramUniform1ui(self->id, getUniformLoc(self, name), v);
}

void shader_setUniform2f(Shader* self, const char* name, const vec2 v) {
  glProgramUniform2f(self->id, getUniformLoc(self, name), v[0], v[1]);
}

void shader_setUniform3f(Shader* self, const char* name, const vec3 v) {
  glProgramUniform3f(self->id, getUniformLoc(self, name), v[0], v[1], v[2]);
}

void shader_setUniform4f(Shader* self, const char* name, const vec4 v) {
  glProgramUniform4f(self->id, getUniformLoc(self, name), v[0], v[1], v[2], v[3]);
}

void shader_setUniformMat4f(Shader* self, const char* name, const mat4 v) {
  glProgramUniformMatrix4fv(self->id, getUniformLoc(self, name), 1, GL_FALSE, (const GLfloat*)v);
}

void shader_delete(Shader* self) {
  assert(self->id);
  glDeleteProgram(self->id);
  self->id = 0;
  LOG_DEBUGf("Deleted shader from [%p]", self);
}

