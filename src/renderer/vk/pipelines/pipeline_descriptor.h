#ifndef PIPELINE_DESCRIPTOR_H
#define PIPELINE_DESCRIPTOR_H

#include <vulkan/vulkan_core.h>

typedef struct Core Core;

typedef struct PipelineDescriptor {
  Core* core;
  VkDescriptorPool descPool;
  VkExtent2D windowExtent;
  VkFormat colorFormat;
  VkFormat depthFormat;
  VkShaderModule vs, fs;
} PipelineDescriptor;

#endif

