#ifndef VERTEX_VK_H
#define VERTEX_VK_H

#include "core/vertex.h"
#include <vulkan/vulkan_core.h>

static const VkVertexInputBindingDescription PT_BINDING_DESCRIPTIONS[] = {
  (VkVertexInputBindingDescription){
    .binding = 0,
    .stride = PT_LAYOUT.stride,
    .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
  },
};

static const VkVertexInputAttributeDescription PT_ATTRIBUTE_DESCRIPTIONS[] = {
  {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(VertexPT, pos)},
  {1, 0, VK_FORMAT_R32G32_SFLOAT   , offsetof(VertexPT, tex)},
};

#endif

