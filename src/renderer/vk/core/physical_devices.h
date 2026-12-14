#ifndef PHYSICAL_DEVICES_H
#define PHYSICAL_DEVICES_H

#include <vulkan/vulkan_core.h>

typedef struct PhysicalDevice {
  struct {
    u8 variant;
    u8 major;
    u8 minor;
    u8 patch;
  } apiVersion;

  VkPhysicalDevice physDevice;
  VkPhysicalDeviceProperties devProps;
  VkSurfaceCapabilitiesKHR surfaceCaps;
  VkPhysicalDeviceMemoryProperties memProps;
  VkPhysicalDeviceFeatures features;
  VkFormat depthFormat;

  u32 numExtensions;
  VkExtensionProperties* extensions;

  u32 numQFamilies;
  VkQueueFamilyProperties* qFamilyProps;
  VkBool32* qSupportsPresent;

  u32 numSurfaceFormats;
  VkSurfaceFormatKHR* surfaceFormats;

  u32 numPresentModes;
  VkPresentModeKHR* presentModes;

} PhysicalDevice;

bool physicalDevice_isExtensionSupported(const PhysicalDevice* self, const char* ext);
VkFormatProperties physicalDevice_getFormatProperties(const PhysicalDevice* self, VkFormat format);

typedef struct PhysicalDevices {
  u32 numDevices;
  PhysicalDevice* devices;
  u32 deviceIdx;
} PhysicalDevices;

[[nodiscard]] PhysicalDevices physicalDevices_create(const VkInstance instance, const VkSurfaceKHR surface);
[[nodiscard]] u32 physicalDevices_selectDevice(PhysicalDevices* self, VkQueueFlags requiredQueueType, bool supportsPresent);
[[nodiscard]] const PhysicalDevice* physicalDevices_selected(const PhysicalDevices* self);
void physicalDevices_destroy(PhysicalDevices* self);

#endif

