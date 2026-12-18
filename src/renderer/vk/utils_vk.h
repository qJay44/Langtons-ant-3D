#ifndef UTILS_VK_H
#define UTILS_VK_H

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vulkan/vk_enum_string_helper.h>
#include "core/window.h"

#define CHECK_VK_RESULT(res, msg)                                              \
  if (res != VK_SUCCESS)                                                       \
    LOG_ERRORf(                                                                \
        "[CHECK_VK_RESULT] Code: [%s], Message: \"%s\"",                       \
        string_VkResult(res),                                                  \
        msg);

static inline VkExtent2D utilsVk_GetWindowExtent(GLFWwindow* window) {
  ivec2s winSize = windowGetSize(window);
  return (VkExtent2D){winSize.x, winSize.y};
}

static inline bool utilsVk_HasStencilComponent(VkFormat format) {
  return format == VK_FORMAT_D32_SFLOAT_S8_UINT || format == VK_FORMAT_D24_UNORM_S8_UINT;
}

VkFormat utilsVk_FindSupportedFormat(
  VkPhysicalDevice physDevice,
  const VkFormat* candidates,
  u32 numCandidates,
  VkImageTiling tiling,
  VkFormatFeatureFlags features
);

u32 utilsVk_GetMemoryTypeIndex(
  const VkPhysicalDeviceMemoryProperties* physDeviceMemProps,
  u32 memTypeBitsMask,
  VkMemoryPropertyFlags reqMemPropFlags
);

u32 utilsVk_GetBytesPerTexFormat(VkFormat format);

#endif

