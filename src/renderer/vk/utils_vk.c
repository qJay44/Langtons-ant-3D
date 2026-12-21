#include "utils_vk.h"

VkFormat utilsVk_FindSupportedFormat(
  VkPhysicalDevice physDevice,
  const VkFormat* candidates,
  u32 numCandidates,
  VkImageTiling tiling,
  VkFormatFeatureFlags features
) {
  for (size_t i = 0; i < numCandidates; i++) {
    VkFormatProperties props;
    VkFormat format = candidates[i];
    vkGetPhysicalDeviceFormatProperties(physDevice, format, &props);

    if (tiling == VK_IMAGE_TILING_LINEAR && (props.linearTilingFeatures & features))
      return format;
    else if (tiling == VK_IMAGE_TILING_OPTIMAL && (props.optimalTilingFeatures & features))
      return format;
  }

  LOG_ERROR("Failed to find supported format");
}

u32 utilsVk_GetMemoryTypeIndex(
  const VkPhysicalDeviceMemoryProperties* physDeviceMemProps,
  u32 memTypeBitsMask,
  VkMemoryPropertyFlags reqMemPropFlags
  ) {
  for (u32 i = 0; i < physDeviceMemProps->memoryTypeCount; i++) {
    const VkMemoryType* memType = &physDeviceMemProps->memoryTypes[i];
    u32 currBitMask = 1 << i;
    bool isCurrMemTypeSupported = memTypeBitsMask & currBitMask;
    bool hasRequiredProps = (memType->propertyFlags & reqMemPropFlags) == reqMemPropFlags;

    if (isCurrMemTypeSupported && hasRequiredProps)
      return i;
  }

  LOG_ERRORf("Can't find memory type for type [%#x], requested mem props: [%#x]", memTypeBitsMask, reqMemPropFlags);
}

u32 utilsVk_GetBytesPerTexFormat(VkFormat format) {
  switch (format) {
    case VK_FORMAT_R8G8B8A8_UNORM:
    case VK_FORMAT_R8G8B8A8_SNORM:
    case VK_FORMAT_R8G8B8A8_SRGB : return 4;
    case VK_FORMAT_R8_SNORM:
    case VK_FORMAT_R8_UNORM: return 1;
    default:
      LOG_ERRORf("Unexpected format [%s]", string_VkFormat(format));
  }
}

