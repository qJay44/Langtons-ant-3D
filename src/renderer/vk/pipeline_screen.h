#ifndef PIPELINE_SCREEN_H
#define PIPELINE_SCREEN_H

#include <vulkan/vulkan_core.h>
#include "pipeline_descriptor.h"
#include "core/queue.h"
#include "core/texture.h"
#include "core/buffer_and_memory.h"

typedef struct PipelineScreen {
  VkDevice device;
  VkDescriptorPool descPool; // shared, don't destroy
  VkPipelineLayout pipelineLayout;
  VkPipeline pipeline;
  VkDescriptorSetLayout descSetLayouts[2];
  VkDescriptorSet descSetsUBO[MAX_FRAMES_IN_FLIGHT];
  VkDescriptorSet descSetTextures;
} PipelineScreen;

typedef struct PipelineScreenGlobalUniformBufferDescriptor {
  mat4s camInvPV;
  vec4s lightDir;   // ignore .w
  vec4s lightColor; // ignore .w
  vec4s camPos;     // ignore .w
  u32 dimSize;
  u32 enabledShadows;
} PipelineScreenUniformBufferDescriptor;

PipelineScreen pipelineScreen_create(const PipelineDescriptor* desc);
void pipelineScreen_bind(PipelineScreen* self, VkCommandBuffer cmdBuf, u32 imageIdx);
void pipelineScreen_updateDescriptorSets(PipelineScreen* self, BufferAndMemory* ubos, Texture* texGrid, Texture* texSkybox);
void pipelineScreen_updateUniformBuffers(PipelineScreen* self, const PipelineScreenUniformBufferDescriptor* uboDesc, BufferAndMemory* ubo);
void pipelineScreen_destroy(PipelineScreen* self);

#endif

