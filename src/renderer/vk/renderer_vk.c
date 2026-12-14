#include "renderer_vk.h"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include "core/core.h" // Another core folder...

typedef struct {
  RendererBase base;
  Core* core;
  int gridDimSize;
} RendererVK;

static void RendererVK_Init(RendererBase* renderer) {
  RendererVK* self = (RendererVK*)renderer;
  self->core = core_create("MyProgram", self->base.window);
  assert(0);
  LOG_DEBUG("Initialized Vulkan renderer")
}

static void RendererVK_Destroy(RendererBase* renderer) {
  RendererVK* self = (RendererVK*)renderer;
  core_destroy(self->core);
  free(self->core);
  LOG_DEBUG("Destroyed Vulkan renderer")
}

static const RendererVTable VTABLE_VK = {
  .init       = RendererVK_Init,
  // .createGrid = RendererGL_CreateGrid,
  // .updateGrid = RendererGL_UpdateGrid,
  // .deleteGrid = RendererGL_DeleteGrid,
  // .beginFrame = RendererGL_BeginFrame,
  // .endFrame   = RendererGL_EndFrame,
  .destroy    = RendererVK_Destroy,
};

RendererBase* createRenderer_vk(int width, int height) {
  if (!glfwVulkanSupported())
    LOG_ERROR("Current GLFW doesn't support Vulkan");

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

  GLFWwindow* window = glfwCreateWindow(width, height, "MyProgram", NULL, NULL);
  if (!window)
    LOG_ERROR("Failed to create window with Vulkan context");

  RendererVK* self = calloc(1, sizeof(RendererVK));
  if (!self)
    LOG_ERROR("Failed to allocate RendererGL");

  self->base.vptr = &VTABLE_VK;
  self->base.window = window;

  LOG_DEBUGf("Created GLFW [%dx%d] window with Vulkan context", width, height);

  return &self->base;
}

