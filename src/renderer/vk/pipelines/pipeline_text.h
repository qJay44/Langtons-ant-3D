#ifndef PIPELINE_TEXT_H
#define PIPELINE_TEXT_H

#include "pipeline_descriptor.h"
#include "../core/texture.h"

typedef struct PipelineText {
  u32 numImages;
  VkDevice device;
  VkDescriptorPool descPool; // shared, don't destroy
  VkPipelineLayout pipelineLayout;
  VkPipeline pipeline;
  VkDescriptorSetLayout descSetLayouts[1]; // 1 global atlas texture
  VkDescriptorSet descSetTexture;
  VkShaderModule vs;
  VkShaderModule fs;
} PipelineText;

typedef struct PipelineTextPushConstants {
  mat4s proj;
  vec4s color;        // ignore .w
  vec4s outlineColor; // ignore .w
} PipelineTextPushConstants;

PipelineText pipelineText_create(const PipelineDescriptor* desc, const PipelineTextPushConstants* push);
void pipelineText_bind(PipelineText* self, VkCommandBuffer cmdBuf, const PipelineTextPushConstants* push);
void pipelineText_updateDescriptorSets(PipelineText* self, Texture* texFontAtlas);
void pipelineText_destroy(PipelineText* self);

#endif

