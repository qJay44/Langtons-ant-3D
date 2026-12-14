#ifndef IMAGE_H
#define IMAGE_H

#include <vulkan/vulkan_core.h>

typedef struct BaseImage {
  VkImage image;
  VkImageView imageView;
  VkImageLayout layout;
  VkFormat format;
  bool isSwapchainImage;
  const char* dbgName;
} BaseImage;

BaseImage baseImage_create(VkImageLayout layout, VkFormat format, bool isSwapchainImage);
BaseImage baseImage_createNamed(VkImageLayout layout, VkFormat format, bool isSwapchainImage, const char* dbgName);

void baseImage_transitionOldToNewLayout(BaseImage* self, VkCommandBuffer cmdBuf, VkImageLayout oldImageLayout, VkImageLayout newImageLayout);
void baseImage_transitionToNewLayout(BaseImage* self, VkCommandBuffer cmdBuf, VkImageLayout newImageLayout);

void baseImage_destroy(BaseImage* self, VkDevice device);

#endif

