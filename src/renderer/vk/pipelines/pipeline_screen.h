#ifndef PIPELINE_SCREEN_H
#define PIPELINE_SCREEN_H

#include "pipeline_descriptor.h"
#include "../core/texture.h"
#include "../core/buffer_and_memory.h"

typedef struct PipelineScreen {
  u32 numImages;
  VkDevice device;
  VkDescriptorPool descPool; // shared, don't destroy
  VkPipelineLayout pipelineLayout;
  VkPipeline pipeline;
} PipelineScreen;

typedef struct PipelineScreenUniformData {
  mat4s camInvPV;
  vec4s lightDir;   // ignore .w
  vec4s lightColor; // ignore .w
  vec4s camPos;     // ignore .w
  u32 dimSize;
} PipelineScreenUniformData;

void pipelineScreen_CreateDescriptorSetLayouts(Core* core, VkDescriptorSetLayout* descSetLayouts);

void pipelineScreen_allocateDescriptorSets(
  PipelineScreen* self,
  VkDescriptorSetLayout* descSetLayouts,
  VkDescriptorSet* descSets,
  u32 numDescSets,
  u32 descSetLayoutIdx
);

PipelineScreen pipelineScreen_create(
  const PipelineDescriptor* desc,
  VkDescriptorSetLayout* descSetLayouts,
  u32 numDescSetLayouts,
  VkBool32 enabledShadows
);

void pipelineScreen_updateDescriptorSets(
  PipelineScreen* self,
  VkDescriptorSet* descSetsUBO,
  u32 numDescSetsUBO,
  VkDescriptorSet descSetTextures,
  BufferAndMemory* ubos,
  Texture* texGrid,
  Texture* texSkybox
);

void pipelineScreen_bind(
  PipelineScreen* self,
  VkDescriptorSet* descSets,
  u32 numDescSets,
  VkCommandBuffer cmdBuf
);

void pipelineScreen_destroy(PipelineScreen* self);

#endif

