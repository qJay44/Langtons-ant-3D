#ifndef PIPELINE_SCREEN_H
#define PIPELINE_SCREEN_H

#include <vulkan/vulkan_core.h>
#include "pipeline_descriptor.h"
#include "core/texture.h"
#include "core/buffer_and_memory.h"

typedef struct PipelineScreen {
  u32 numImages;
  VkDevice device;
  VkDescriptorPool descPool; // shared, don't destroy
  VkPipelineLayout pipelineLayout;
  VkPipeline pipeline;
  VkDescriptorSetLayout descSetLayouts[2]; // UBO, Textures
  VkDescriptorSet* descSetsUBO;
  VkDescriptorSet descSetTextures;
  VkShaderModule vs;
  VkShaderModule fs;
} PipelineScreen;

typedef struct PipelineScreenUniformData {
  mat4s camInvPV;
  vec4s lightDir;   // ignore .w
  vec4s lightColor; // ignore .w
  vec4s camPos;     // ignore .w
  u32 dimSize;
  u32 enabledShadows;
} PipelineScreenUniformData;

PipelineScreen pipelineScreen_create(const PipelineDescriptor* desc);
void pipelineScreen_bind(PipelineScreen* self, VkCommandBuffer cmdBuf, u32 imageIdx);
void pipelineScreen_updateDescriptorSets(PipelineScreen* self, BufferAndMemory* ubos, Texture* texGrid, Texture* texSkybox);
void pipelineScreen_destroy(PipelineScreen* self);

#endif

