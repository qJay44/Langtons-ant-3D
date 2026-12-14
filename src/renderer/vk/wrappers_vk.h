#ifndef WRAPPERS_H
#define WRAPPERS_H

#include "vulkan/vulkan_core.h"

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
  VkImage image,
  VkFormat format,
  VkImageAspectFlags aspectFlags,
  u32 mipLevels,
  bool isCubemap
);

VkSampler wrappersVk_createTextureSampler(
  VkDevice device,
  VkFilter magFilter,
  VkFilter minFilter,
  VkSamplerAddressMode addressMode
);

#endif

