#include "renderer_vk.h"

#include "cglm/struct/cam.h"
#include "cglm/struct/vec2.h"
#include "cglm/struct/vec4.h"
#include "core/camera.h"
#include "core/core.h" // Another core folder...
#include "core/light.h"
#include "core/text/text_stream.h"
#include "pipelines/pipeline_screen.h"
#include "pipelines/pipeline_text.h"
#include "renderer/vk/shader.h"
#include "sim/ant.h"
#include "utils_vk.h"
#include "wrappers_vk.h"

typedef struct TextInfo {
  TextStream textStream;
  vec2s posRenderer;
  vec2s posFps;
  vec2s posSteps;
  vec2s posActiveVoxels;
  vec2s posStepsPerFrame;
  vec2s posStates;
} TextInfo;

typedef struct UpdateInfo {
  const void* dataStart;
  size_t dataSize;
  VkBufferImageCopy region;
} UpdateInfo;

typedef struct RendererVK {
  RendererBase base;

  Core* core;
  VkDevice device;
  Queue queue;
  u32 numImages;
  bool framebufferResized;

  VkDescriptorPool descriptorPool; // Using for both pipelines

  VkDescriptorSetLayout descSetLayouts[2]; // UBO, Textures
  VkDescriptorSet* descSetsUBO;
  VkDescriptorSet descSetTextures;
  VkShaderModule shaderVoxelVS, shaderVoxelFS;
  PipelineScreen pipelinesScreen[2];

  PipelineText pipelineText;
  PipelineTextPushConstants pipelineTextPushConstants;

  BufferAndMemory* uniformBuffers;
  BufferAndMemory* stagingGridBuffers;
  BufferAndMemory* textVerticesBuffers;
  VkCommandBuffer* cmdBufsScreen;

  Font font;
  Texture textureGrid; // Has dedicated create and destroy functions
  Texture textureSkybox;
  Texture textureFontAtlas;
  UpdateInfo pendingUpdateInfo;
  TextInfo textInfo;
  void** textMappedVerticesBuffers;
  u32 gridDimSize;
} RendererVK;

static void vk_createTextures(RendererVK* self) {
  self->textureSkybox = texture_createNamed(self->core, "Skybox");
  textureCubemap_loadFromFile(&self->textureSkybox, "res/tex/cubemaps/Cubemap_Sky_01-512x512.png");

  self->font = font_create("res/fonts/Minecraft.otf", 22, 0);
  self->textureFontAtlas = texture_createNamed(self->core, "Font atlas");

  TextureDescriptor atlasDesc = {
    .tex = &self->textureFontAtlas,
    .imgType = VK_IMAGE_TYPE_2D,
    .imgExtent = {
      .width  = self->font.atlasSize,
      .height = self->font.atlasSize,
      .depth  = 1
    },
    .format = VK_FORMAT_R8_UNORM,
    .magFilter = VK_FILTER_LINEAR,
    .minFilter = VK_FILTER_LINEAR,
    .aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT,
    .addressMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
    .pixels = self->font.atlasBuf,
  };

  core_createTextureFromData(self->core, &atlasDesc);

  wrappersVk_beginCommandBuffer(self->core->copyCmdBuf, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
  baseImage_transitionToNewLayout(&self->textureFontAtlas.baseImage, self->core->copyCmdBuf, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
  wrappersVk_endCommandBufferErrMsg(self->core->copyCmdBuf, "Failed to transition atlas image layout");
  core_submitCopyCommand(self->core);
}

static void vk_createDescriptorPool(RendererVK* self) {
  u32 commonCount = self->numImages;
  u32 maxSets = (commonCount + 1) + 1; // set 0: uniforms per image, set 1: textures, set 0: font atlas texture (text pipeline)

  u32 textureCount = 1 + 1 + 1; // Grid and Skybox per pipeline, + Font atlas
  u32 uniformBufferCount = commonCount * 1; // 1 UBO per image

  self->descriptorPool = core_createDescriptorPool(self->core, textureCount, uniformBufferCount, maxSets);
  LOG_DEBUG("Created descriptor pool");
}

static void vk_createPipelines(RendererVK* self) {
  createShaderModuleFromText(&self->shaderVoxelVS, self->device, "src/renderer/vk/shaders/voxel.vert");
  createShaderModuleFromText(&self->shaderVoxelFS, self->device, "src/renderer/vk/shaders/voxel.frag");

  self->descSetsUBO = malloc(self->numImages * sizeof(self->descSetsUBO[0]));

  PipelineDescriptor pipelineDesc = {
    .core = self->core,
    .descPool = self->descriptorPool,
    .windowExtent = utilsVk_GetWindowExtent(self->base.window),
    .colorFormat = self->core->swapchainSurfaceFormat.format,
    .depthFormat = physicalDevices_selected(&self->core->physDevices)->depthFormat,
    .vs = self->shaderVoxelVS,
    .fs = self->shaderVoxelFS,
  };

  vec2s winSize = windowGetSizef(self->base.window);
  self->pipelineTextPushConstants = (PipelineTextPushConstants){
    .proj = glms_ortho(0.f, winSize.x, 0.f, winSize.y, -1.f, 1.f),
    .color = glms_vec4_one(),
  };

  pipelineScreen_CreateDescriptorSetLayouts(self->core, self->descSetLayouts);

  self->pipelinesScreen[0] = pipelineScreen_create(&pipelineDesc, self->descSetLayouts, 2, false);
  self->pipelinesScreen[1] = pipelineScreen_create(&pipelineDesc, self->descSetLayouts, 2, true);
  self->pipelineText = pipelineText_create(&pipelineDesc);

  pipelineScreen_allocateDescriptorSets(&self->pipelinesScreen[0], self->descSetLayouts, self->descSetsUBO, self->numImages, 0);
  pipelineScreen_allocateDescriptorSets(&self->pipelinesScreen[1], self->descSetLayouts, &self->descSetTextures, 1, 1);

  LOG_DEBUG("Created Screen and Text pipelines");
}

static void vk_createUniformBuffers(RendererVK* self) {
  self->uniformBuffers = core_createUniformBufferPerImage(self->core, sizeof(PipelineScreenUniformData));
}

static void vk_createTextInfo(RendererVK* self) {
  vec2s winSize = windowGetSizef(self->base.window);
  vec2s textOffset = vec2s_from_2f(0.f, -40.f);
  TextInfo* textInfo = &self->textInfo;
  textInfo->textStream = textStream_create(&self->font);

  textInfo->posFps      = glms_vec2_mul(winSize, vec2s_from_2f(0.975f, 0.97f));
  textInfo->posRenderer = glms_vec2_mul(winSize, vec2s_from_2f(0.005f, 0.97f));
  textInfo->posSteps         = glms_vec2_add(textInfo->posRenderer, textOffset);
  textInfo->posActiveVoxels  = glms_vec2_add(textInfo->posSteps, textOffset);
  textInfo->posStepsPerFrame = glms_vec2_add(textInfo->posActiveVoxels, textOffset);
  textInfo->posStates        = glms_vec2_add(textInfo->posStepsPerFrame, textOffset);

  const PhysicalDevice* physDevice = physicalDevices_selected(&self->core->physDevices);
  VkBufferUsageFlags usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
  VkMemoryPropertyFlags props = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
  VkDeviceSize size = TEXT_MAX_VERTICES * sizeof(VertexPT);

  for (u32 i = 0; i < self->numImages; i++) {
    self->textVerticesBuffers[i] = bufferAndMemory_create(
      self->device,
      &physDevice->memProps,
      size,
      usage,
      props
    );

    VkResult res = vkMapMemory(
      self->device,
      self->textVerticesBuffers[i].mem,
      0,
      size,
      0,
      &self->textMappedVerticesBuffers[i]
    );
    CHECK_VK_RESULT(res, "Failed to map text vertices buffers");
  }

  pipelineText_updateDescriptorSets(&self->pipelineText, &self->textureFontAtlas);

  LOG_DEBUG("Created text info");
}

static void vk_allocateCommandBuffers(RendererVK* self) {
  self->cmdBufsScreen = core_allocateCommandBuffersNamed(self->core, self->numImages, "Screen");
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

static void vk_recordScreenCommandBuffers(RendererVK* self, u32 imageIndex, bool enabledShadows) {
  VkCommandBuffer cmdBuf = self->cmdBufsScreen[imageIndex];
  wrappersVk_beginCommandBuffer(cmdBuf, VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT);

  // ----- Grid update pass -------------------------------------------------------------------------------------------------------- //

  baseImage_transitionToNewLayout(&self->textureGrid.baseImage,
    cmdBuf,
    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

  vkCmdCopyBufferToImage(cmdBuf,
    self->stagingGridBuffers[imageIndex].buffer,
    self->textureGrid.baseImage.image,
    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
    1,
    &self->pendingUpdateInfo.region);

  baseImage_transitionToNewLayout(&self->textureGrid.baseImage,
    cmdBuf,
    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

  // ----- Render pass ------------------------------------------------------------------------------------------------------------- //

  baseImage_transitionToNewLayout(&self->core->swapchainImages[imageIndex],
    cmdBuf,
    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

  vk_beginRendering(self, cmdBuf, self->core->swapchainImages[imageIndex].imageView, NULL, true);

  VkDescriptorSet activeDescSets[2] = {self->descSetsUBO[imageIndex], self->descSetTextures};
  pipelineScreen_bind(&self->pipelinesScreen[enabledShadows], activeDescSets, 2, cmdBuf);
  vkCmdDraw(cmdBuf, 6, 1, 0, 0);

  VkBuffer buffers[] = {self->textVerticesBuffers[imageIndex].buffer};
  VkDeviceSize offsets[] = {0};
  pipelineText_bind(&self->pipelineText, cmdBuf, &self->pipelineTextPushConstants);
  vkCmdBindVertexBuffers(cmdBuf, 0, 1, buffers, offsets);
  vkCmdDraw(cmdBuf, self->textInfo.textStream.activeVertices, 1, 0, 0);

  vk_endRendering(self, cmdBuf);

  baseImage_transitionToNewLayout(&self->core->swapchainImages[imageIndex],
    cmdBuf,
    VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);

  // --------------------------------------------------------------------------------------------------------------------------------- //

  wrappersVk_endCommandBufferErrMsg(cmdBuf, "Failed to record screen command buffer");
}

static void vk_updateUniformBuffers(RendererVK* self, const FrameData* frameData, u32 imageIndex) {
  PipelineScreenUniformData uboDesc = {
    .camInvPV = frameData->cam->pvInv,
    .lightDir = vec4s_from_vec3s(frameData->light->dir),
    .lightColor = vec4s_from_vec3s(frameData->light->color),
    .camPos = vec4s_from_vec3s(frameData->cam->position),
    .dimSize = self->gridDimSize,
  };

  bufferAndMemory_update(&self->uniformBuffers[imageIndex], self->device, &uboDesc, sizeof(PipelineScreenUniformData));
}

static void vk_updateTextInfo(RendererVK* self, const FrameData* frameData, u32 imageIndex) {
  TextInfo* textInfo = &self->textInfo;

  textStream_newFrame(&textInfo->textStream);
  textStream_addTextFmt(&textInfo->textStream, textInfo->posFps,           "%d",              (int)(1.f / frameData->dt));
  textStream_addTextFmt(&textInfo->textStream, textInfo->posRenderer,      "Vulkan %d.%d",    self->core->instanceVersion.major, self->core->instanceVersion.minor);
  textStream_addTextFmt(&textInfo->textStream, textInfo->posSteps,         "Steps: %zu",      frameData->ant->steps);
  textStream_addTextFmt(&textInfo->textStream, textInfo->posActiveVoxels,  "Voxels: %zu",     frameData->grid->activeVoxels);
  textStream_addTextFmt(&textInfo->textStream, textInfo->posStepsPerFrame, "Speed: x%zu",     frameData->ant->stepsPerFrame);
  textStream_addTextFmt(&textInfo->textStream, textInfo->posStates,        "States: %d / %d", frameData->ant->activeStates, ANT_MAX_STATES);

  memcpy(
    self->textMappedVerticesBuffers[imageIndex],
    textInfo->textStream.vertices,
    textInfo->textStream.activeVertices * sizeof(textInfo->textStream.vertices[0])
  );
}

static void vk_freeCommandBuffers(RendererVK* self) {
  core_freeCommandBuffers(self->core, self->cmdBufsScreen, self->numImages);
}

static void vk_destroyTextInfo(RendererVK* self) {
  for (u32 i = 0; i < self->numImages; i++)
    bufferAndMemory_destroy(&self->textVerticesBuffers[i], self->device);
  LOG_DEBUG("Destroyed text info");
}

static void vk_destroyUniformBuffers(RendererVK* self) {
  for (u32 i = 0; i < self->numImages; i++)
    bufferAndMemory_destroy(&self->uniformBuffers[i], self->device);
  free(self->uniformBuffers);
  LOG_DEBUG("Destroyed uniform buffers");
}

static void vk_destroyPipeline(RendererVK* self) {
  vkDestroyShaderModule(self->device, self->shaderVoxelVS, NULL);
  vkDestroyShaderModule(self->device, self->shaderVoxelFS, NULL);

  for (u32 i = 0; i < 2; i++)
    vkDestroyDescriptorSetLayout(self->device, self->descSetLayouts[i], NULL);

  pipelineScreen_destroy(&self->pipelinesScreen[0]);
  pipelineScreen_destroy(&self->pipelinesScreen[1]);
  pipelineText_destroy(&self->pipelineText);

  free(self->descSetsUBO);
  LOG_DEBUG("Destroyed Screen Pipeline");
}

static void vk_destroyDescriptorPool(RendererVK* self) {
  vkDestroyDescriptorPool(self->device, self->descriptorPool, NULL);
  LOG_DEBUG("Destroyed descriptor pool");
}

static void vk_destroyTextures(RendererVK* self) {
  texture_destroy(&self->textureSkybox);
  texture_destroy(&self->textureFontAtlas);
  font_delete(&self->font);
}

static void RendererVK_Init(RendererBase* renderer) {
  RendererVK* self = (RendererVK*)renderer;

  self->core = core_create("MyProgram", self->base.window);
  self->device = self->core->device;
  self->queue = self->core->queue;
  self->numImages = self->core->numSwapchainImages;
  self->textVerticesBuffers = malloc(self->numImages * sizeof(self->textVerticesBuffers[0]));
  self->textMappedVerticesBuffers = malloc(self->numImages * sizeof(self->textMappedVerticesBuffers[0]));

  vk_createTextures(self);
  vk_createDescriptorPool(self);
  vk_createPipelines(self);
  vk_createUniformBuffers(self);
  vk_createTextInfo(self);

  vk_allocateCommandBuffers(self);

  LOG_DEBUG("Initialized Vulkan renderer");
}

static void RendererVK_OnResize(RendererBase* renderer) {
  RendererVK* self = (RendererVK*)renderer;
  self->framebufferResized = true;
  LOG_DEBUG("Vulkan resize callback");
}

static void RendererVK_CreateGrid(RendererBase* renderer, int dimSize) {
  RendererVK* self = (RendererVK*)renderer;

  const PhysicalDevice* physDevice = physicalDevices_selected(&self->core->physDevices);
  VkBufferUsageFlags stagingUsage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
  VkMemoryPropertyFlags stagingProperties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
  VkDeviceSize stagingSize = dimSize * dimSize * dimSize * sizeof(u8);

  self->gridDimSize = dimSize;
  self->textureGrid = texture_createNamed(self->core, "Grid");
  self->stagingGridBuffers = malloc(self->numImages * sizeof(self->stagingGridBuffers[0]));
  self->pendingUpdateInfo.region = (VkBufferImageCopy){
    .bufferOffset = 0,
    .bufferRowLength = dimSize,
    .bufferImageHeight = dimSize,
    .imageSubresource = {
      .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
      .mipLevel = 0,
      .baseArrayLayer = 0,
      .layerCount = 1,
    },
    // Update the fields below inisde the grid update function
    .imageOffset = {},
    .imageExtent = {},
  };

  for (u32 i = 0; i < self->numImages; i++)
    self->stagingGridBuffers[i] = bufferAndMemory_create(
      self->device,
      &physDevice->memProps,
      stagingSize,
      stagingUsage,
      stagingProperties
    );

  TextureDescriptor gridDesc = {
    .tex = &self->textureGrid,
    .imgType = VK_IMAGE_TYPE_3D,
    .imgExtent = {
      .width  = dimSize,
      .height = dimSize,
      .depth  = dimSize,
    },
    .format = VK_FORMAT_R8_UINT,
    .magFilter = VK_FILTER_NEAREST,
    .minFilter = VK_FILTER_NEAREST,
    .aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT,
    .addressMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
  };

  VkImageUsageFlags gridUsage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
  core_createTextureEmpty(self->core, gridUsage, &gridDesc);

  wrappersVk_beginCommandBuffer(self->core->copyCmdBuf, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
  baseImage_transitionToNewLayout(&self->textureGrid.baseImage, self->core->copyCmdBuf, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
  wrappersVk_endCommandBufferErrMsg(self->core->copyCmdBuf, "Failed to transition grid image layout");
  core_submitCopyCommand(self->core);

  pipelineScreen_updateDescriptorSets(
    &self->pipelinesScreen[0],
    self->descSetsUBO,
    self->numImages,
    self->descSetTextures,
    self->uniformBuffers,
    &self->textureGrid,
    &self->textureSkybox
  );

  // pipelineScreen_updateDescriptorSets(&self->pipelinesScreen[1], self->uniformBuffers, &self->textureGrid, &self->textureSkybox);

  LOG_DEBUG("Created grid");
}

static void RendererVK_UpdateGrid(RendererBase* renderer, ivec3s min, ivec3s max, const u8* gridBuffer) {
  RendererVK* self = (RendererVK*)renderer;
  u32 startIdx = min.x + (min.y + min.z * self->gridDimSize) * self->gridDimSize;
  u32 endIdx   = max.x + (max.y + max.z * self->gridDimSize) * self->gridDimSize;
  const u8* dataStart = gridBuffer + startIdx;
  size_t dataUpdateSize = (endIdx - startIdx + 1) * sizeof(u8);

  self->pendingUpdateInfo.dataStart = dataStart;
  self->pendingUpdateInfo.dataSize = dataUpdateSize;
  self->pendingUpdateInfo.region.imageOffset = (VkOffset3D){min.x, min.y, min.z};
  self->pendingUpdateInfo.region.imageExtent = (VkExtent3D){
    .width  = max.x - min.x + 1,
    .height = max.y - min.y + 1,
    .depth  = max.z - min.z + 1,
  };
}

static void RendererVK_DeleteGrid(RendererBase* renderer) {
  RendererVK* self = (RendererVK*)renderer;

  vkDeviceWaitIdle(self->device);
  texture_destroy(&self->textureGrid);
  LOG_DEBUG("Deleted grid");
}

static void RendererVK_BeginFrame(RendererBase* renderer, const FrameData* frameData) {
  RendererVK* self = (RendererVK*)renderer;

  // ----- Resize check ------------------------------------------------------------------------------------------------------------ //

  u32 imageIndex;
  VkResult acquireResult = queue_acquireNextImage(&self->queue, &imageIndex);

  if (self->framebufferResized ||
      acquireResult == VK_ERROR_OUT_OF_DATE_KHR ||
      acquireResult == VK_SUBOPTIMAL_KHR
  ) {
    core_recreateSwapchain(self->core);
    self->framebufferResized = false;
    self->queue = self->core->queue;

    vec2s winSize = windowGetSizef(self->base.window);
    self->pipelineTextPushConstants = (PipelineTextPushConstants){
      .proj = glms_ortho(0.f, winSize.x, 0.f, winSize.y, -1.f, 1.f),
      .color = glms_vec4_one(),
    };

    vec2s textOffset = vec2s_from_2f(0.f, -40.f);
    TextInfo* textInfo = &self->textInfo;
    textInfo->posFps      = glms_vec2_mul(winSize, vec2s_from_2f(0.975f, 0.97f));
    textInfo->posRenderer = glms_vec2_mul(winSize, vec2s_from_2f(0.005f, 0.97f));
    textInfo->posSteps         = glms_vec2_add(textInfo->posRenderer, textOffset);
    textInfo->posActiveVoxels  = glms_vec2_add(textInfo->posSteps, textOffset);
    textInfo->posStepsPerFrame = glms_vec2_add(textInfo->posActiveVoxels, textOffset);
    textInfo->posStates        = glms_vec2_add(textInfo->posStepsPerFrame, textOffset);

    return;
  }

  // ----- Updates ----------------------------------------------------------------------------------------------------------------- //

  bufferAndMemory_update(&self->stagingGridBuffers[imageIndex], self->device, self->pendingUpdateInfo.dataStart, self->pendingUpdateInfo.dataSize);
  vk_updateTextInfo(self, frameData, imageIndex);
  vk_updateUniformBuffers(self, frameData, imageIndex);

  vk_recordScreenCommandBuffers(self, imageIndex, frameData->enabledShadows);

  // ----- Present (Draw) ---------------------------------------------------------------------------------------------------------- //

  queue_submitAsync(&self->queue, &self->cmdBufsScreen[imageIndex], 1, imageIndex);
  VkResult presentResult = queue_present(&self->queue, imageIndex);

  if (presentResult == VK_ERROR_OUT_OF_DATE_KHR || presentResult == VK_SUBOPTIMAL_KHR)
    self->framebufferResized = true;

  // --------------------------------------------------------------------------------------------------------------------------------- //
}

static void RendererVK_EndFrame(RendererBase* renderer) {
  (void)renderer;
}

static void RendererVK_Destroy(RendererBase* renderer) {
  LOG_DEBUG("---------------------------------------- Destroying Vulkan renderer ----------------------------------------");
  RendererVK* self = (RendererVK*)renderer;

  vkDeviceWaitIdle(self->device);

  for (u32 i = 0; i < self->numImages; i++) {
    bufferAndMemory_destroy(&self->stagingGridBuffers[i], self->device);
    vkUnmapMemory(self->device, self->textVerticesBuffers[i].mem);
  }

  vk_freeCommandBuffers(self);

  vk_destroyTextInfo(self);
  vk_destroyTextures(self);
  vk_destroyUniformBuffers(self);
  vk_destroyPipeline(self);
  vk_destroyDescriptorPool(self);

  core_destroy(self->core);
  free(self->core);
  free(self->stagingGridBuffers);
  free(self->textVerticesBuffers);
  free(self->textMappedVerticesBuffers);

  LOG_DEBUG("Destroyed Vulkan renderer");
}

static const RendererVTable VTABLE_VK = {
  .init       = RendererVK_Init,
  .onResize   = RendererVK_OnResize,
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
  glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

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

