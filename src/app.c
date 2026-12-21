#include "app.h"

#include "cglm/struct/vec3.h"
#include "GLFW/glfw3.h"
#include "renderer/gl/renderer_gl.h"
#include "core/window.h"
#include "renderer/vk/renderer_vk.h"

static void AppUpdateInputs(App* self, float dt) {
  vec3s forward = self->camera.orientation;
  vec3s up = self->camera.up;
  vec3s right = glms_normalize(glms_cross(forward, up));

  vec3s totalMove = {{0, 0, 0}};
  float scale = 1.f;

  if (glfwGetKey(self->window, GLFW_KEY_W) == GLFW_PRESS) totalMove = glms_vec3_addadd(totalMove, forward, totalMove);
  if (glfwGetKey(self->window, GLFW_KEY_A) == GLFW_PRESS) totalMove = glms_vec3_addadd(totalMove, glms_vec3_negate(right), totalMove);
  if (glfwGetKey(self->window, GLFW_KEY_S) == GLFW_PRESS) totalMove = glms_vec3_addadd(totalMove, glms_vec3_negate(forward), totalMove);
  if (glfwGetKey(self->window, GLFW_KEY_D) == GLFW_PRESS) totalMove = glms_vec3_addadd(totalMove, right, totalMove);
  if (glfwGetKey(self->window, GLFW_KEY_SPACE)        == GLFW_PRESS) totalMove = glms_vec3_addadd(totalMove, up, totalMove);
  if (glfwGetKey(self->window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) totalMove = glms_vec3_addadd(totalMove, glms_vec3_negate(up), totalMove);
  if (glfwGetKey(self->window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) scale = self->camera.speedMult;

  scale *= self->camera.speed * dt;
  self->camera.position = glms_vec3_muladds(totalMove, scale, self->camera.position);
}

static void AppPushGridUpdateRange(App* self, AntRange range) {
  rendererUpdateGrid(self->renderer, range.min, range.max, self->grid.buffer);
}

App* appCreate(int width, int height, RendererBackend rendererBackend) {
  App* self = (App*)calloc(1, sizeof(App));

  glfwSetErrorCallback(windowErrorCallback);

  LOG_INFOf("GLFW config: [%s]", glfwGetVersionString());

  if (getenv("ENABLE_VULKAN_RENDERDOC_CAPTURE") && glfwPlatformSupported(GLFW_PLATFORM_X11)) {
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
    LOG_INFO("RenderDoc detected, using X11 platform");
  }

  glfwInit();

  RendererBase* renderer = rendererBackend == RendererBackend_OpenGL
                               ? createRenderer_gl(width, height)
                               : createRenderer_vk(width, height);
  rendererInit(renderer);

  glfwSetWindowUserPointer(renderer->window, self);
  glfwSetKeyCallback(renderer->window, windowKeyCallback);
  glfwSetCursorPosCallback(renderer->window, windowCursorPosCallback);
  glfwSetFramebufferSizeCallback(renderer->window, windowFramebufferSizeCallback);
  glfwSetInputMode(renderer->window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

  self->renderer = renderer;
  self->window = renderer->window;

  self->grid = grid_allocate(256);
  rendererCreateGrid(renderer, self->grid.dimSize);

  self->ant = antCreateDefault(&self->grid);
  self->ant.stepsPerFrame = 1;

  self->camera = cameraCreateDefault();
  self->camera.position = vec3s_from_1f(self->grid.dimSize * 0.5f + 5.f);

  self->light = lightCreateDefault();

  LOG_DEBUG("Created app");

  return self;
}

void appWindowKeyCallback(App* self, int key, int scancode, int action, int mods) {
  (void)scancode;
  (void)mods;

  switch (key) {
    case GLFW_KEY_ESCAPE:
      glfwSetWindowShouldClose(self->window, GLFW_TRUE);
      break;
    case GLFW_KEY_1:
      if (action == GLFW_PRESS) {
        self->ant.stepsPerFrame >>= 1;
      }
      break;
    case GLFW_KEY_2:
      if (action == GLFW_PRESS) {
        if (self->ant.stepsPerFrame == 0u)
          self->ant.stepsPerFrame = 1;
        else
          self->ant.stepsPerFrame <<= 1;
        self->ant.stepsPerFrame = MIN(self->ant.stepsPerFrame, 1024u);
      }
      break;
    case GLFW_KEY_R:
      if (action == GLFW_PRESS) {
        antRandomizeRules(&self->ant, &self->grid);
        self->resetGrid = true;
      }
      break;
    case GLFW_KEY_F:
      if (action == GLFW_PRESS)
        self->enabledShadows = !self->enabledShadows;
      break;
  }
}

void appWindowCursorPosCallback(App* self, double x, double y) {
  vec2s pos = {.x = x, .y = y};
  cameraMoveCallback(&self->camera, pos, windowGetSizef(self->window));

  vec2s winCenter = windowGetCenter(self->window);
  glfwSetCursorPos(self->window, winCenter.x, winCenter.y);
}

void appWindowFramebufferSizeCallback(App* self, int width, int height) {
  (void)width;
  (void)height;
  rendererOnResize(self->renderer);
  cameraSetPerspectiveProjection(&self->camera, glm_rad(60.f), windowGetAspectRatio(self->window), 0.1f, 100.f);
}

void appRender(App* self) {
  cameraSetPerspectiveProjection(&self->camera, glm_rad(60.f), windowGetAspectRatio(self->window), 0.1f, 100.f);

  FrameData frameData = {
    .cam   = &self->camera,
    .light = &self->light,
    .ant   = &self->ant,
    .grid  = &self->grid,
  };

  LOG_DEBUG("Starting app render loop");

  float prevTime = glfwGetTime() + 1e-6f;

  while (!glfwWindowShouldClose(self->window)) {
    glfwPollEvents();

    float currTime = glfwGetTime();
    float dt = currTime - prevTime;
    prevTime = currTime;

    AppUpdateInputs(self, dt);
    cameraUpdate(&self->camera);

    frameData.dt = dt;
    frameData.enabledShadows = self->enabledShadows;

    if (self->resetGrid) {
      self->resetGrid = false;
      assert(self->grid.dimSize);
      int max = self->grid.dimSize - 1;
      AppPushGridUpdateRange(self, (AntRange){{{0, 0, 0}}, {{max, max, max}}});
    } else {
      AntRange gridUpdateRange = antUpdate(&self->ant, &self->grid);
      AppPushGridUpdateRange(self, gridUpdateRange);
    }

    rendererBeginFrame(self->renderer, &frameData);
    rendererEndFrame(self->renderer);
  }

  LOG_DEBUG("Exitted app render loop");
}

void appDestroy(App* self) {
  rendererDeleteGrid(self->renderer);
  rendererDestroy(self->renderer);
  glfwTerminate();
  free(self->renderer);
  LOG_DEBUG("Destroyed app");
}

