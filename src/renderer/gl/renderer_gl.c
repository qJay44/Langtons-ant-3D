#include "renderer_gl.h"

#include "glad/gl.h"
#include "GLFW/glfw3.h"

#include "cglm/struct/cam.h"
#include "cglm/struct/vec2.h"
#include "core/camera.h"
#include "core/light.h"
#include "core/text/text_stream.h"
#include "core/window.h"
#include "glad/gl.h"
#include "renderer/gl/mesh/mesh.h"
#include "renderer/gl/texture/texture2D.h"
#include "renderer/gl/texture/texture3D.h"
#include "sim/ant.h"
#include "texture/textureCubemap.h"
#include "utils.h"

#define GL_API_VERSION_MAJOR 4
#define GL_API_VERSION_MINOR 6

typedef struct TextInfo {
  TextStream textStream;
  MeshArrays mesh;
  Shader* shader;
  vec2s posRenderer;
  vec2s posFps;
  vec2s posSteps;
  vec2s posActiveVoxels;
  vec2s posStepsPerFrame;
  vec2s posStates;
} TextInfo;

typedef struct GUI {
  Font font;
  Texture2D texFontAtlas;
  TextInfo textInfo;
} GUI;

typedef struct RendererGL {
  RendererBase base;
  bool framebufferResized;
  VAO vaoScreen;
  Texture3D textureGrid;
  int gridDimSize;
  Shader shaderVoxel;
  Shader shaderText;
  TextureCubemap textureSkybox;
  GUI gui;
} RendererGL;

#ifndef NDEBUG

static void GLAPIENTRY MessageCallback(
  GLenum source,
  GLenum type,
  GLuint id,
  GLenum severity,
  GLsizei length,
  const GLchar* message,
  const void* userParam
) {
  bool stop = true;

  switch (source) {
    case GL_DEBUG_SOURCE_SHADER_COMPILER:
      return; // Handled by the Shader class itself
  }

  // Suppress annoying SIMD32 callback (drastical changes between loads)
  if (type == GL_DEBUG_TYPE_PERFORMANCE) {
    stop = false;
  }

  if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) {
    _LOG_PRINTf(_LOG_CLR_LIGHT_CYAN, "OpenGL",
      "source = 0x%x, id = 0x%x type = 0x%x, severity = 0x%x, message = %s",
      source,
      id,
      type,
      severity,
      message);
    return;
  }

  if (stop) {
    _LOG_PRINTf(_LOG_CLR_LIGHT_RED, "OpenGL",
      "source = 0x%x, id = 0x%x type = 0x%x, severity = 0x%x, message = %s",
      source,
      id,
      type,
      severity,
      message);
    exit(EXIT_FAILURE);
  } else {
    _LOG_PRINTf(_LOG_CLR_LIGHT_YELLOW, "OpenGL",
      "source = 0x%x, id = 0x%x type = 0x%x, severity = 0x%x, message = %s",
      source,
      id,
      type,
      severity,
      message);
  }

  (void)length;
  (void)userParam;
}

#endif

static void gl_createGui(RendererGL* self) {
  self->gui.font = font_create("res/fonts/Minecraft.otf", 22, 0);

  TextureDescriptor atlasDesc = texture2D_defaultDesc;
  atlasDesc.internalFormat = GL_R8;
  atlasDesc.format = GL_RED;

  image2D atlasImg = {
    .width = self->gui.font.atlasSize,
    .height = self->gui.font.atlasSize,
    .pixels = self->gui.font.atlasBuf,
  };

  self->gui.texFontAtlas = texture2D_createFromMemory(&atlasDesc, &atlasImg);

  MeshData meshData = {0};
  meshData.verticesSize = TEXT_MAX_VERTICES * sizeof(VertexPT);
  meshData.layout = PT_LAYOUT;

  vec2s winSize = windowGetSizef(self->base.window);
  vec2s textOffset = vec2s_from_2f(0.f, -40.f);
  TextInfo* textInfo = &self->gui.textInfo;

  textInfo->textStream = textStream_create(&self->gui.font);
  textInfo->mesh       = meshArrays_create(&meshData, GL_DYNAMIC_DRAW);
  textInfo->shader     = &self->shaderText;

  textInfo->posFps      = glms_vec2_mul(winSize, vec2s_from_2f(0.975f, 0.97f));
  textInfo->posRenderer = glms_vec2_mul(winSize, vec2s_from_2f(0.005f, 0.97f));
  textInfo->posSteps         = glms_vec2_add(textInfo->posRenderer, textOffset);
  textInfo->posActiveVoxels  = glms_vec2_add(textInfo->posSteps, textOffset);
  textInfo->posStepsPerFrame = glms_vec2_add(textInfo->posActiveVoxels, textOffset);
  textInfo->posStates        = glms_vec2_add(textInfo->posStepsPerFrame, textOffset);
}

static void gl_updateGui(RendererGL* self, const FrameData* frameData) {
  TextInfo* textInfo = &self->gui.textInfo;
  textStream_newFrame(&textInfo->textStream);
  textStream_addTextFmt(&textInfo->textStream, textInfo->posFps,           "%d",              (int)(1.f / frameData->dt));
  textStream_addTextFmt(&textInfo->textStream, textInfo->posRenderer,      "OpenGL %d.%d",    GL_API_VERSION_MAJOR, GL_API_VERSION_MINOR);
  textStream_addTextFmt(&textInfo->textStream, textInfo->posSteps,         "Steps: %zu",      frameData->ant->steps);
  textStream_addTextFmt(&textInfo->textStream, textInfo->posActiveVoxels,  "Voxels: %zu",     frameData->grid->activeVoxels);
  textStream_addTextFmt(&textInfo->textStream, textInfo->posStepsPerFrame, "Speed: x%zu",     frameData->ant->stepsPerFrame);
  textStream_addTextFmt(&textInfo->textStream, textInfo->posStates,        "States: %d / %d", frameData->ant->activeStates, ANT_MAX_STATES);

  MeshData meshData = {
    .vertices = (float*)textInfo->textStream.vertices,
    .verticesSize = textInfo->textStream.activeVertices * sizeof(VertexPT),
    .layout = PT_LAYOUT,
  };

  meshArrays_updateBufferVBO(&self->gui.textInfo.mesh, &meshData, 0);
}

static void gl_drawGui(RendererGL* self) {
  glDepthMask(GL_FALSE);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  TextInfo* textInfo = &self->gui.textInfo;
  shader_setUniform3f(&self->shaderText, "u_color", textInfo->textStream.color.raw);
  shader_setUniform3f(&self->shaderText, "u_colorOutline", textInfo->textStream.colorOutline.raw);
  glBindTextureUnit(0, self->gui.texFontAtlas);

  meshArrays_draw(&textInfo->mesh, &self->shaderText);

  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);
}

static void gl_deleteGui(RendererGL* self) {
  meshArrays_delete(&self->gui.textInfo.mesh);
  texture2D_delete(&self->gui.texFontAtlas);
  font_delete(&self->gui.font);
}

static void RendererGL_Init(RendererBase* renderer) {
  RendererGL* self = (RendererGL*)renderer;

  if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress))
    LOG_ERROR("Failed to initialize GLAD");

#ifndef NDEBUG
  glEnable(GL_DEBUG_OUTPUT);
  glDebugMessageCallback(MessageCallback, 0);
#else
  glDisable(GL_DEBUG_OUTPUT);
#endif

  vao_create(&self->vaoScreen, 1);
  self->shaderVoxel = shader_create("voxel.vert", "voxel.frag", NULL);
  self->shaderText = shader_create("text.vert", "text.frag", NULL);

  TextureDescriptor skyboxDesc = textureCubemap_defaultDesc;
  skyboxDesc.internalFormat = GL_SRGB8;
  self->textureSkybox = textureCubemap_createFromImagep(&skyboxDesc, "res/tex/cubemaps/Cubemap_Sky_01-512x512.png");

  gl_createGui(self);

  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);

  vec2s winSize = windowGetSizef(renderer->window);
  mat4s proj = glms_ortho(0.f, winSize.x, 0.f, winSize.y, -1.f, 1.f);
  shader_setUniformMat4f(&self->shaderText, "u_proj", proj.raw);
  glViewport(0, 0, winSize.x, winSize.y);

  LOG_DEBUG("Initialized OpenGL renderer");
}

static void RendererGL_OnResize(RendererBase* renderer) {
  RendererGL* self = (RendererGL*)renderer;
  self->framebufferResized = true;

  vec2s winSize = windowGetSizef(renderer->window);
  mat4s proj = glms_ortho(0.f, winSize.x, 0.f, winSize.y, -1.f, 1.f);
  shader_setUniformMat4f(&self->shaderText, "u_proj", proj.raw);
  glViewport(0, 0, winSize.x, winSize.y);

  vec2s textOffset = vec2s_from_2f(0.f, -40.f);
  TextInfo* textInfo = &self->gui.textInfo;
  textInfo->posFps      = glms_vec2_mul(winSize, vec2s_from_2f(0.975f, 0.97f));
  textInfo->posRenderer = glms_vec2_mul(winSize, vec2s_from_2f(0.005f, 0.97f));
  textInfo->posSteps         = glms_vec2_add(textInfo->posRenderer, textOffset);
  textInfo->posActiveVoxels  = glms_vec2_add(textInfo->posSteps, textOffset);
  textInfo->posStepsPerFrame = glms_vec2_add(textInfo->posActiveVoxels, textOffset);
  textInfo->posStates        = glms_vec2_add(textInfo->posStepsPerFrame, textOffset);

  LOG_DEBUG("OpenGL resize callback");
}

static void RendererGL_CreateGrid(RendererBase* renderer, int dimSize) {
  RendererGL* self = (RendererGL*)renderer;

  TextureDescriptor gridDesc = {
    .target         = GL_TEXTURE_3D,
    .internalFormat = GL_R8UI,
    .format         = GL_RED_INTEGER,
    .type           = GL_UNSIGNED_BYTE,
    .minFilter      = GL_NEAREST,
    .magFilter      = GL_NEAREST,
    .wrapS          = GL_CLAMP_TO_EDGE,
    .wrapT          = GL_CLAMP_TO_EDGE,
    .wrapR          = GL_CLAMP_TO_EDGE,
    .genMipMap      = false
  };

  self->textureGrid = texture3D_createEmpty(&gridDesc, dimSize, dimSize, dimSize);
  self->gridDimSize = dimSize;
}

static void RendererGL_UpdateGrid(RendererBase* renderer, ivec3s min, ivec3s max, const u8* gridBuffer) {
  RendererGL* self = (RendererGL*)renderer;
  GLuint width  = (max.x - min.x) + 1;
  GLuint height = (max.y - min.y) + 1;
  GLuint depth  = (max.z - min.z) + 1;

  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, self->gridDimSize);
  glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, self->gridDimSize);
  glPixelStorei(GL_UNPACK_SKIP_PIXELS, min.x);
  glPixelStorei(GL_UNPACK_SKIP_ROWS, min.y);
  glPixelStorei(GL_UNPACK_SKIP_IMAGES, min.z);

  glTextureSubImage3D(self->textureGrid, 0, min.x, min.y, min.z, width, height, depth, GL_RED_INTEGER, GL_UNSIGNED_BYTE, gridBuffer);

  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
  glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, 0);
  glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
  glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
  glPixelStorei(GL_UNPACK_SKIP_IMAGES, 0);
}

static void RendererGL_DeleteGrid(RendererBase* renderer) {
  RendererGL* self = (RendererGL*)renderer;
  texture3D_delete(&self->textureGrid);
}

static void RendererGL_BeginFrame(RendererBase* renderer, const FrameData* frameData) {
  RendererGL* self = (RendererGL*)renderer;

  // ----- Updates ----------------------------------------------------------------------------------------------------------------- //

  if (self->framebufferResized) {

    int width = 0, height = 0;
    glfwGetFramebufferSize(self->base.window, &width, &height);

    while (!width || !height) {
      glfwWaitEvents();
      glfwGetFramebufferSize(self->base.window, &width, &height);
    }

    glViewport(0, 0, width, height);
    self->framebufferResized = false;
  }

  gl_updateGui(self, frameData);

  glClearColor(0.f, 0.f, 0.f, 1.f);
  glClear(GL_COLOR_BUFFER_BIT);

  // ----- Render main scene ------------------------------------------------------------------------------------------------------- //

  shader_use(&self->shaderVoxel);
  shader_setUniformMat4f(&self->shaderVoxel, "u_camInvPV", frameData->cam->pvInv.raw);
  shader_setUniform3f(&self->shaderVoxel, "u_lightDir", frameData->light->dir.raw);
  shader_setUniform3f(&self->shaderVoxel, "u_lightColor", frameData->light->color.raw);
  shader_setUniform3f(&self->shaderVoxel, "u_camPos", frameData->cam->position.raw);
  shader_setUniform1ui(&self->shaderVoxel, "u_dimSize", frameData->grid->dimSize);
  shader_setUniform1i(&self->shaderVoxel, "u_enabledShadows", frameData->enabledShadows);

  glBindTextureUnit(0, self->textureGrid);
  glBindTextureUnit(1, self->textureSkybox);
  glBindVertexArray(self->vaoScreen.id);
  glDrawArrays(GL_TRIANGLES, 0, 6);

  // ----- Render GUI -------------------------------------------------------------------------------------------------------------- //

  gl_drawGui(self);

  // --------------------------------------------------------------------------------------------------------------------------------- //
}

static void RendererGL_EndFrame(RendererBase* renderer) {
  glfwSwapBuffers(renderer->window);
}

static void RendererGL_Destroy(RendererBase* renderer) {
  RendererGL* self = (RendererGL*)renderer;

  gl_deleteGui(self);
  textureCubemap_delete(&self->textureSkybox);
  shader_delete(&self->shaderVoxel);
  shader_delete(&self->shaderText);
  vao_delete(&self->vaoScreen);

  glfwDestroyWindow(renderer->window);

  LOG_DEBUG("Destroyed OpenGL renderer");
}

static const RendererVTable VTABLE_GL = {
  .init       = RendererGL_Init,
  .onResize   = RendererGL_OnResize,
  .createGrid = RendererGL_CreateGrid,
  .updateGrid = RendererGL_UpdateGrid,
  .deleteGrid = RendererGL_DeleteGrid,
  .beginFrame = RendererGL_BeginFrame,
  .endFrame   = RendererGL_EndFrame,
  .destroy    = RendererGL_Destroy,
};

RendererBase* createRenderer_gl(int width, int height) {
  glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, GL_API_VERSION_MAJOR);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, GL_API_VERSION_MINOR);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef NDEBUG
  glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_FALSE);
#else
  glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
#endif

  GLFWwindow* window = glfwCreateWindow(width, height, "MyProgram", NULL, NULL);
  if (!window)
    LOG_ERROR("Failed to create window with OpenGL context");

  glfwMakeContextCurrent(window);

  RendererGL* self = calloc(1, sizeof(RendererGL));
  if (!self)
    LOG_ERROR("Failed to allocate RendererGL");

  self->base.vptr = &VTABLE_GL;
  self->base.window = window;

  LOG_DEBUGf("Created GLFW [%dx%d] window with OpenGL context", width, height);

  return &self->base;
}

