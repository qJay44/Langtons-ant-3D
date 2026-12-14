#include "base_image.h"

#include "../wrappers_vk.h"

BaseImage baseImage_create(VkImageLayout layout, VkFormat format, bool isSwapchainImage) {
  BaseImage self = {
    .layout = layout,
    .format = format,
    .isSwapchainImage = isSwapchainImage,
  };

  return self;
}

BaseImage baseImage_createNamed(VkImageLayout layout, VkFormat format, bool isSwapchainImage, const char* dbgName) {
  BaseImage self = {
    .layout = layout,
    .format = format,
    .isSwapchainImage = isSwapchainImage,
    .dbgName = dbgName,
  };

  return self;
}

void baseImage_transitionOldToNewLayout(BaseImage* self, VkCommandBuffer cmdBuf, VkImageLayout oldImageLayout, VkImageLayout newImageLayout)  {
  wrappersVk_imageMemBarrier2(cmdBuf, self->image, self->format, 1, 1, 0, oldImageLayout, newImageLayout);
  self->layout = newImageLayout;
}

void baseImage_transitionToNewLayout(BaseImage* self, VkCommandBuffer cmdBuf, VkImageLayout newImageLayout) {
  baseImage_transitionOldToNewLayout(self, cmdBuf, self->layout, newImageLayout);
}

void baseImage_destroy(BaseImage* self, VkDevice device) {
  if (self->imageView != VK_NULL_HANDLE) vkDestroyImageView(device, self->imageView, NULL);
  self->imageView = VK_NULL_HANDLE;

  if (!self->isSwapchainImage) {
    if (self->image != VK_NULL_HANDLE) vkDestroyImage(device, self->image, NULL);
    self->image = VK_NULL_HANDLE;
  }
}

