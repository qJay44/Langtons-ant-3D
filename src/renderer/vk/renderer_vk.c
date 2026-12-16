#include "renderer_vk.h"
#include "renderer/vk/pipeline_screen.h"
#include "renderer/vk/utils_vk.h"
#include "renderer/vk/wrappers_vk.h"
#include "shader.h"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include "core/core.h" // Another core folder...
#include "core/camera.h"
#include "core/light.h"
#include "pipeline_descriptor.h"

typedef struct RendererVK {
  RendererBase base;
  u32 gridDimSize;

  Core* core;
  VkDevice device;
  Queue queue;
  VkShaderModule shaderModuleScreenVS;
  VkShaderModule shaderModuleScreenFS;
  VkDescriptorPool descriptorPool;
  PipelineScreen pipelineScreen;
  VkCommandBuffer* cmdBufsScreen;
  BufferAndMemory* uniformBuffers;
// TODO: -->
  Texture* textureGrid;
  Texture* textureSkybox;
} RendererVK;

static void vk_createShaders(RendererVK* self) {
  createShaderModuleFromText(&self->shaderModuleScreenVS, self->device, "src/renderer/vk/shaders/voxel.vert");
  createShaderModuleFromText(&self->shaderModuleScreenFS, self->device, "src/renderer/vk/shaders/voxel.frag");
  LOG_DEBUG("Created shader modules");
}

static void vk_createDescriptorPool(RendererVK* self) {
  u32 commonCount = MAX_FRAMES_IN_FLIGHT;
  u32 maxSets = commonCount + 1; // set 0: uniforms per image, set 1: global textures

  u32 textureCount = 2; // Grid and Skybox
  u32 uniformBufferCount = commonCount * 1; // 1 global UBO

  self->descriptorPool = core_createDescriptorPool(self->core, textureCount, uniformBufferCount, maxSets);
  LOG_DEBUG("Created descriptor pool");
}

static void vk_createPipeline(RendererVK* self) {
  PipelineDescriptor pipelineDesc = {
    .core = self->core,
    .descPool = self->descriptorPool,
    .vs = self->shaderModuleScreenVS,
    .fs = self->shaderModuleScreenFS,
    .windowExtent = utilsVk_GetWindowExtent(self->base.window),
    .colorFormat = self->core->swapchainSurfaceFormat.format,
  };

  self->pipelineScreen = pipelineScreen_create(&pipelineDesc);
  LOG_DEBUG("Created Screen Pipeline");
}

static void vk_createUniformBuffers(RendererVK* self) {
  self->uniformBuffers = core_createUniformBuffers(self->core, sizeof(PipelineScreenUniformBufferDescriptor));
  pipelineScreen_updateDescriptorSets(&self->pipelineScreen, self->uniformBuffers, self->textureGrid, self->textureSkybox);
}

static void vk_allocateCommandBuffers(RendererVK* self) {
  self->cmdBufsScreen = core_allocateCommandBuffers(self->core, MAX_FRAMES_IN_FLIGHT);
}

static void vk_beginRendering(
  RendererVK* self,
  VkCommandBuffer cmdBuf,
  VkImageView imageView,
  VkImageView depthView,
  bool isFirstCommandBuffer
) {
  if (isFirstCommandBuffer) {
    VkClearValue clearColor = {
      .color = {{0, 0, 0, 1}},
    };

    VkClearValue clearDepth = {
      .depthStencil = {.depth = 1.f, .stencil = 0},
    };

    core_beginDynamicRendering(self->core, cmdBuf, imageView, depthView, &clearColor, &clearDepth);
  } else {
    core_beginDynamicRendering(self->core, cmdBuf, imageView, depthView, NULL, NULL);
  }
}

static void vk_endRendering(RendererVK* self, VkCommandBuffer cmdBuf) {
  core_endDynamicRendering(self->core, cmdBuf);
}

static void vk_recordScreenCommandBuffers(RendererVK* self) {
  for (u32 i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    VkCommandBuffer cmdBuf = self->cmdBufsScreen[i];
    wrappersVk_beginCommandBuffer(cmdBuf, VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT);

    baseImage_transitionOldToNewLayout(&self->core->swapchainImages[i],
      cmdBuf,
      VK_IMAGE_LAYOUT_UNDEFINED,
      VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    vk_beginRendering(self, cmdBuf, self->core->swapchainImages[i].imageView, NULL, true);
    pipelineScreen_bind(&self->pipelineScreen, cmdBuf, i);
    vkCmdDraw(cmdBuf, 6, 1, 0, 0);
    vk_endRendering(self, cmdBuf);

    baseImage_transitionToNewLayout(&self->core->swapchainImages[i],
      cmdBuf,
      VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    wrappersVk_endCommandBufferErrMsg(cmdBuf, "Failed to record command buffer");
  }
}

static void vk_updateUniformBuffers(RendererVK* self, const FrameData* frameData) {
  PipelineScreenUniformBufferDescriptor uboDesc = {
    .camInvPV = frameData->cam->pvInv,
    .lightDir = vec4s_from_vec3s(frameData->light->dir),
    .lightColor = vec4s_from_vec3s(frameData->light->color),
    .camPos = vec4s_from_vec3s(frameData->cam->position),
    .dimSize = self->gridDimSize,
    .enabledShadows = frameData->enabledShadows,
  };

  pipelineScreen_updateUniformBuffers(&self->pipelineScreen, &uboDesc, self->uniformBuffers);
}

static void vk_freeCommandBuffers(RendererVK* self) {
  core_freeCommandBuffers(self->core, self->cmdBufsScreen, MAX_FRAMES_IN_FLIGHT);
  free(self->cmdBufsScreen);
}

static void vk_destroyUniformBuffers(RendererVK* self) {
  bufferAndMemory_destroy(self->uniformBuffers, self->device);
  free(self->uniformBuffers);
  LOG_DEBUG("Destroyed uniform buffers");
}

static void vk_destroyPipeline(RendererVK* self) {
  pipelineScreen_destroy(&self->pipelineScreen);
  LOG_DEBUG("Destroyed Screen Pipeline");
}

static void vk_destroyDescriptorPool(RendererVK* self) {
  vkDestroyDescriptorPool(self->device, self->descriptorPool, NULL);
  LOG_DEBUG("Destroyed descriptor pool");
}

static void vk_destroyShaders(RendererVK* self) {
  vkDestroyShaderModule(self->device, self->shaderModuleScreenVS, NULL);
  vkDestroyShaderModule(self->device, self->shaderModuleScreenFS, NULL);
  LOG_DEBUG("Destroyed shaders");
}

static void RendererVK_Init(RendererBase* renderer) {
  RendererVK* self = (RendererVK*)renderer;

  self->core = core_create("MyProgram", self->base.window);
  self->device = self->core->device;
  self->queue = self->queue;

  vk_createShaders(self);
  vk_createDescriptorPool(self);
  vk_createPipeline(self);
  vk_createUniformBuffers(self);

  vk_allocateCommandBuffers(self);
  vk_recordScreenCommandBuffers(self);

  assert(0);
  LOG_DEBUG("Initialized Vulkan renderer")
}

static void RendererVK_BeginFrame(RendererBase* renderer, const FrameData* frameData) {
  RendererVK* self = (RendererVK*)renderer;

  u32 imageIndex = queue_acquireNextImage(&self->queue);
  vk_updateUniformBuffers(self, frameData);

  queue_submitAsync(&self->queue, self->cmdBufsScreen, MAX_FRAMES_IN_FLIGHT, imageIndex);
  queue_present(&self->queue, imageIndex);
}

static void RendererVK_CreateGrid(RendererBase* renderer, int dimSize) {
}

static void RendererVK_UpdateGrid(RendererBase* renderer, ivec3s min, ivec3s max, const void* gridBuffer) {
}

static void RendererVK_DeleteGrid(RendererBase* renderer) {
}

static void RendererVK_EndFrame(RendererBase* renderer) {
  (void)renderer;
}

static void RendererVK_Destroy(RendererBase* renderer) {
  RendererVK* self = (RendererVK*)renderer;

  vk_freeCommandBuffers(self);

  vk_destroyUniformBuffers(self);
  vk_destroyPipeline(self);
  vk_destroyDescriptorPool(self);
  vk_destroyShaders(self);

  core_destroy(self->core);
  free(self->core);

  LOG_DEBUG("Destroyed Vulkan renderer")
}

static const RendererVTable VTABLE_VK = {
  .init       = RendererVK_Init,
  .createGrid = RendererVK_CreateGrid,
  .updateGrid = RendererVK_UpdateGrid,
  .deleteGrid = RendererVK_DeleteGrid,
  .beginFrame = RendererVK_BeginFrame,
  .endFrame   = RendererVK_EndFrame,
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

