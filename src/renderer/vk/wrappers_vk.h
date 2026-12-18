#ifndef WRAPPERS_H
#define WRAPPERS_H

#include "vulkan/vulkan_core.h"

typedef struct TextureDescriptor TextureDescriptor;

void wrappersVk_beginCommandBuffer(VkCommandBuffer commandBuffer, VkCommandBufferUsageFlags usageFlags);
void wrappersVk_endCommandBuffer(VkCommandBuffer commandBuffer);
void wrappersVk_endCommandBufferErrMsg(VkCommandBuffer commandBuffer, const char* errMsg);
VkSemaphore wrappersVk_createSemaphore(VkDevice device);

void wrappersVk_imageMemBarrier(
  VkCommandBuffer cmdBuf,
  VkImage image,
  VkFormat format,
  u32 layerCount,
  u32 mipLevels,
  u32 baseMipLevel,
  VkImageLayout oldLayout,
  VkImageLayout newLayout
);

void wrappersVk_imageMemBarrier2(
  VkCommandBuffer cmdBuf,
  VkImage image,
  VkFormat format,
  u32 layerCount,
  u32 mipLevels,
  u32 baseMipLevel,
  VkImageLayout oldLayout,
  VkImageLayout newLayout
);

VkImageView wrappersVk_createImageView(
  VkDevice device,
  u32 mipLevels,
  const TextureDescriptor* desc
);

VkSampler wrappersVk_createTextureSampler(
  VkDevice device,
  const TextureDescriptor* desc
);

#endif

