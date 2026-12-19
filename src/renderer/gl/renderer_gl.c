#include "renderer_gl.h"

#include "glad/gl.h"
#include "GLFW/glfw3.h"

#include "cglm/struct/cam.h"
#include "cglm/struct/vec2.h"
#include "core/window.h"
#include "glad/gl.h"
#include "renderer/gl/texture/texture3D.h"
#include "text.h"
#include "core/camera.h"
#include "core/light.h"
#include "sim/ant.h"
#include "sim/grid.h"
#include "texture/textureCubemap.h"

typedef struct {
  Font font;
  Texture2D texAtlasMinecraft;
  Text textFps;
  Text textSteps;
  Text textInstances;
  Text textStepsPerFrame;
  Text textStates;
} GUI;

typedef struct {
  RendererBase base;
  VAO vaoScreen;
  Texture3D textureGrid;
  int gridDimSize;
  Shader shaderVoxel;
  Shader shaderText;
  TextureCubemap textureSkybox;
  GUI gui;
} RendererVK;

static void createGui(GUI* gui) {
  gui->font = font_create("res/fonts/Minecraft.otf", 22, 0);

  TextureDescriptor atlasDesc = texture2D_defaultDesc;
  atlasDesc.internalFormat = GL_R8;
  atlasDesc.format = GL_RED;

  image2D atlasImg = {
    .width = gui->font.atlasSize,
    .height = gui->font.atlasSize,
    .pixels = gui->font.atlasBuf,
  };

  gui->texAtlasMinecraft = texture2D_createFromMemory(&atlasDesc, &atlasImg);
  gui->textFps           = text_create(&gui->font, gui->texAtlasMinecraft, "60");
  gui->textSteps         = text_create(&gui->font, gui->texAtlasMinecraft, "0");
  gui->textInstances     = text_create(&gui->font, gui->texAtlasMinecraft, "0");
  gui->textStepsPerFrame = text_create(&gui->font, gui->texAtlasMinecraft, "0");
  gui->textStates        = text_create(&gui->font, gui->texAtlasMinecraft, "0");
}

static void deleteGui(GUI* gui) {
  font_delete(&gui->font);
  text_delete(&gui->textFps);
  text_delete(&gui->textSteps);
  text_delete(&gui->textInstances);
  text_delete(&gui->textStepsPerFrame);
  text_delete(&gui->textStates);
}

static void RendererGL_Init(RendererBase* renderer) {
  RendererVK* self = (RendererVK*)renderer;

  vec2s winSize = windowGetSizef(renderer->window);

  if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress))
    LOG_ERROR("Failed to initialize GLAD");

  vao_create(&self->vaoScreen, 1);
  self->shaderVoxel = shader_create("voxel.vert", "voxel.frag", NULL);
  self->shaderText = shader_create("text.vert", "text.frag", NULL);

  TextureDescriptor skyboxDesc = textureCubemap_defaultDesc;
  skyboxDesc.internalFormat = GL_SRGB8;
  self->textureSkybox = textureCubemap_createFromImagep(&skyboxDesc, "res/tex/cubemaps/Cubemap_Sky_01-512x512.png");

  createGui(&self->gui);
  self->gui.textFps.pos = glms_vec2_mul(winSize, (vec2s){{0.975f, 0.97f}});
  self->gui.textSteps.pos = glms_vec2_mul(winSize, (vec2s){{0.005f, 0.97f}});

  text_setPosUnderOther(&self->gui.textInstances, &self->gui.textSteps, (vec2s){{0.f, -20.f}});
  text_setPosUnderOther(&self->gui.textStepsPerFrame, &self->gui.textInstances, (vec2s){{0.f, -20.f}});
  text_setPosUnderOther(&self->gui.textStates, &self->gui.textStepsPerFrame, (vec2s){{0.f, -20.f}});

  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);

  glViewport(0, 0, winSize.x, winSize.y);

  LOG_DEBUG("initialized OpenGL renderer");
}

static void RendererGL_CreateGrid(RendererBase* renderer, int dimSize) {
  RendererVK* self = (RendererVK*)renderer;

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

static void RendererGL_UpdateGrid(RendererBase* renderer, ivec3s min, ivec3s max, const void* gridBuffer) {
  RendererVK* self = (RendererVK*)renderer;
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

  glPixelStorei(GL_UNPACK_ALIGNMENT, 0);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
  glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, 0);
  glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
  glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
  glPixelStorei(GL_UNPACK_SKIP_IMAGES, 0);
}

static void RendererGL_DeleteGrid(RendererBase* renderer) {
  RendererVK* self = (RendererVK*)renderer;
  texture3D_delete(&self->textureGrid);
}

static void RendererGL_BeginFrame(RendererBase* renderer, const FrameData* frameData) {
  RendererVK* self = (RendererVK*)renderer;
  vec2s winSize = windowGetSizef(renderer->window);

  // ----- Updates ----------------------------------------------------------------------------------------------------------------- //

  // Do this on the app side?
  text_setTexti(&self->gui.textFps, (int)(1.f / frameData->dt));
  text_setTextFmt(&self->gui.textSteps, "Steps: %zu", frameData->ant->steps);
  text_setTextFmt(&self->gui.textInstances, "Voxels: %zu", frameData->grid->activeVoxels);
  text_setTextFmt(&self->gui.textStepsPerFrame, "Speed: x%zu", frameData->ant->stepsPerFrame);
  text_setTextFmt(&self->gui.textStates, "States: %d / %d", frameData->ant->activeStates, ANT_MAX_STATES);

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

  // ----- Render text ------------------------------------------------------------------------------------------------------------- //

  mat4s proj = glms_ortho(0.f, winSize.x, 0.f, winSize.y, -1.f, 1.f);
  shader_setUniformMat4f(&self->shaderText, "u_proj", proj.raw);

  glDepthMask(GL_FALSE);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  text_draw(&self->gui.textFps, &self->shaderText);
  text_draw(&self->gui.textSteps, &self->shaderText);
  text_draw(&self->gui.textStepsPerFrame, &self->shaderText);
  text_draw(&self->gui.textInstances, &self->shaderText);
  text_draw(&self->gui.textStates, &self->shaderText);

  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);

  // --------------------------------------------------------------------------------------------------------------------------------- //
}

static void RendererGL_EndFrame(RendererBase* renderer) {
  glfwSwapBuffers(renderer->window);
}

static void RendererGL_Destroy(RendererBase* renderer) {
  RendererVK* self = (RendererVK*)renderer;

  deleteGui(&self->gui);
  textureCubemap_delete(&self->textureSkybox);
  shader_delete(&self->shaderVoxel);
  shader_delete(&self->shaderText);
  vao_delete(&self->vaoScreen);

  glfwDestroyWindow(renderer->window);

  LOG_DEBUG("Destroyed OpenGL renderer");
}

static const RendererVTable VTABLE_GL = {
  .init       = RendererGL_Init,
  .createGrid = RendererGL_CreateGrid,
  .updateGrid = RendererGL_UpdateGrid,
  .deleteGrid = RendererGL_DeleteGrid,
  .beginFrame = RendererGL_BeginFrame,
  .endFrame   = RendererGL_EndFrame,
  .destroy    = RendererGL_Destroy,
};

RendererBase* createRenderer_gl(int width, int height) {
  glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow* window = glfwCreateWindow(width, height, "MyProgram", NULL, NULL);
  if (!window)
    LOG_ERROR("Failed to create window with OpenGL context");

  glfwMakeContextCurrent(window);

  RendererVK* self = calloc(1, sizeof(RendererVK));
  if (!self)
    LOG_ERROR("Failed to allocate RendererGL");

  self->base.vptr = &VTABLE_GL;
  self->base.window = window;

  LOG_DEBUGf("Created GLFW [%dx%d] window with OpenGL context", width, height);

  return &self->base;
}

