#include "physical_devices.h"

#include "../utils_vk.h"

static void PrintImageUsageFlags(const VkImageUsageFlags flags) {
  if (flags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT)             LOG_DEBUG("Image usage transfer src is supported");
  if (flags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)             LOG_DEBUG("Image usage transfer dest is supported");
  if (flags & VK_IMAGE_USAGE_SAMPLED_BIT)                  LOG_DEBUG("Image usage sampled is supported");
  if (flags & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)         LOG_DEBUG("Image usage color attachment is supported");
  if (flags & VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) LOG_DEBUG("Image usage depth stencil attachment is supported");
  if (flags & VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT)     LOG_DEBUG("Image usage transient attachment is supported");
  if (flags & VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT)         LOG_DEBUG("Image usage input attachment is supported");
}

static void StringifyMemoryProperty(VkMemoryPropertyFlags flags, char* dst) {
  if (flags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)     strcat(dst, "DEVICE LOCAL, ");
  if (flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)     strcat(dst, "HOST VISIBLE, ");
  if (flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)    strcat(dst, "HOST COHERENT, ");
  if (flags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT)      strcat(dst, "HOST CACHED, ");
  if (flags & VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT) strcat(dst, "LAZILY ALLOCATED, ");
  if (flags & VK_MEMORY_PROPERTY_PROTECTED_BIT)        strcat(dst, "PROTECTED, ");

  size_t len = strlen(dst);
  if (len > 1)
    dst[len - 2] = '\0';
}

static VkFormat FindDepthFormat(const VkPhysicalDevice physDevice) {
  u32 numCandidates = 3;
  VkFormat candidates[] = {
    VK_FORMAT_D32_SFLOAT,
    VK_FORMAT_D32_SFLOAT_S8_UINT,
    VK_FORMAT_D24_UNORM_S8_UINT,
  };

  VkFormat depthFormat = utilsVk_FindSupportedFormat(
    physDevice,
    candidates,
    numCandidates,
    VK_IMAGE_TILING_OPTIMAL,
    VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT
  );

  return depthFormat;
}

static void PhysicalDevices_populateApiVersion(PhysicalDevice* self) {
  u32 apiVer = self->devProps.apiVersion;

  self->apiVersion.variant = VK_API_VERSION_MAJOR(apiVer);
  self->apiVersion.major   = VK_API_VERSION_MAJOR(apiVer);
  self->apiVersion.minor   = VK_API_VERSION_MINOR(apiVer);
  self->apiVersion.patch   = VK_API_VERSION_PATCH(apiVer);

  LOG_DEBUGf("\tAPI version: %d.%d.%d.%d",
    self->apiVersion.variant,
    self->apiVersion.major,
    self->apiVersion.minor,
    self->apiVersion.patch
  );
}

static void PhysicalDevices_populateExtensions(PhysicalDevice* self) {
  VkResult res = vkEnumerateDeviceExtensionProperties(self->physDevice, NULL, &self->numExtensions, NULL);
  CHECK_VK_RESULT(res, "vkEnumerateDeviceExtensionProperties (1)");

  self->extensions = malloc(self->numExtensions * sizeof(self->extensions[0]));
  res = vkEnumerateDeviceExtensionProperties(self->physDevice, NULL, &self->numExtensions, self->extensions);
  CHECK_VK_RESULT(res, "vkEnumerateDeviceExtensionProperties (2)");

  LOG_DEBUG_VERBOSE("Supported extensions:");
  for (size_t i = 0; i < self->numExtensions; i++)
    LOG_DEBUGf_VERBOSE("\t%s", self->extensions[i].extensionName);
}

bool physicalDevice_isExtensionSupported(const PhysicalDevice* self, const char* ext) {
  bool ret = false;

  for (size_t i = 0; i < self->numExtensions; i++) {
    if (!strcmp(self->extensions[i].extensionName, ext)) {
      ret = true;
      break;
    }
  }

  LOG_DEBUGf("Device extension [%s] [%s] supported", ext, ret ? "is" : "is not");

  return ret;
}

VkFormatProperties physicalDevice_getFormatProperties(const PhysicalDevice* self, VkFormat format) {
  VkFormatProperties props;
  vkGetPhysicalDeviceFormatProperties(self->physDevice, format, &props);
  return props;
}

PhysicalDevices physicalDevices_create(const VkInstance instance, const VkSurfaceKHR surface) {
  PhysicalDevices self = {0};

  VkResult res = vkEnumeratePhysicalDevices(instance, &self.numDevices, NULL);
  CHECK_VK_RESULT(res, "vkEnumeratePhysicalDevices (1)");
  LOG_DEBUGf("Num physical devices: [%d]", self.numDevices);

  self.devices = malloc(self.numDevices * sizeof(self.devices[0]));
  VkPhysicalDevice* devicesHandles = malloc(self.numDevices * sizeof(VkPhysicalDevice));

  res = vkEnumeratePhysicalDevices(instance, &self.numDevices, devicesHandles);
  CHECK_VK_RESULT(res, "vkEnumeratePhysicalDevices (2)");

  for (u32 i = 0; i < self.numDevices; i++) {
    PhysicalDevice* myPhysDevice = &self.devices[i];
    VkPhysicalDevice vulkanPhysDevice = devicesHandles[i];

    myPhysDevice->physDevice = vulkanPhysDevice;
    vkGetPhysicalDeviceProperties(vulkanPhysDevice, &myPhysDevice->devProps);
    LOG_DEBUGf("Device name: [%s]", myPhysDevice->devProps.deviceName);

    PhysicalDevices_populateApiVersion(myPhysDevice);
    PhysicalDevices_populateExtensions(myPhysDevice);

    vkGetPhysicalDeviceQueueFamilyProperties(vulkanPhysDevice, &myPhysDevice->numQFamilies, NULL);
    LOG_DEBUGf("Num of family queues: [%u]", myPhysDevice->numQFamilies);
    myPhysDevice->qFamilyProps = malloc(myPhysDevice->numQFamilies * sizeof(myPhysDevice->qFamilyProps[0]));
    myPhysDevice->qSupportsPresent = malloc(myPhysDevice->numQFamilies * sizeof(myPhysDevice->qSupportsPresent[0]));
    vkGetPhysicalDeviceQueueFamilyProperties(vulkanPhysDevice, &myPhysDevice->numQFamilies, myPhysDevice->qFamilyProps);

    for (u32 q = 0; q < myPhysDevice->numQFamilies; q++) {
      const VkQueueFamilyProperties QFamilyProp = myPhysDevice->qFamilyProps[q];

      LOG_DEBUGf("\tFamily: [%u], Num queues: [%u]", q, QFamilyProp.queueCount);
      VkQueueFlags flags = QFamilyProp.queueFlags;
      LOG_DEBUGf("\tGFX: [%s], Compute: [%s], Transfer: [%s], Sparse binding: [%s]",
        flags & VK_QUEUE_GRAPHICS_BIT       ? "Yes" : "No",
        flags & VK_QUEUE_COMPUTE_BIT        ? "Yes" : "No",
        flags & VK_QUEUE_TRANSFER_BIT       ? "Yes" : "No",
        flags & VK_QUEUE_SPARSE_BINDING_BIT ? "Yes" : "No"
      );

      res = vkGetPhysicalDeviceSurfaceSupportKHR(vulkanPhysDevice, q, surface, &myPhysDevice->qSupportsPresent[q]);
      CHECK_VK_RESULT(res, "vkGetPhysicalDeviceSurfaceSupportKHR");
    }

    res = vkGetPhysicalDeviceSurfaceFormatsKHR(vulkanPhysDevice, surface, &myPhysDevice->numSurfaceFormats, NULL);
    CHECK_VK_RESULT(res, "vkGetPhysicalDeviceSurfaceFormatsKHR (1)");
    assert(myPhysDevice->numSurfaceFormats);

    myPhysDevice->surfaceFormats = malloc(myPhysDevice->numSurfaceFormats * sizeof(myPhysDevice->surfaceFormats[0]));
    res = vkGetPhysicalDeviceSurfaceFormatsKHR(vulkanPhysDevice, surface, &myPhysDevice->numSurfaceFormats, myPhysDevice->surfaceFormats);
    CHECK_VK_RESULT(res, "vkGetPhysicalDeviceSurfaceFormatsKHR (2)");

    for (u32 f = 0; f < myPhysDevice->numSurfaceFormats; f++) {
      const VkSurfaceFormatKHR surfaceFormat = myPhysDevice->surfaceFormats[f];
      LOG_DEBUGf_VERBOSE("\tFormat: [%#010x], color space: [%#010x]", (s32)surfaceFormat.format, (s32)surfaceFormat.colorSpace);
    }

    res = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vulkanPhysDevice, surface, &myPhysDevice->surfaceCaps);
    CHECK_VK_RESULT(res, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");

    PrintImageUsageFlags(myPhysDevice->surfaceCaps.supportedUsageFlags);

    res = vkGetPhysicalDeviceSurfacePresentModesKHR(vulkanPhysDevice, surface, &myPhysDevice->numPresentModes, NULL);
    CHECK_VK_RESULT(res, "vkGetPhysicalDeviceSurfacePresentModesKHR (1)");
    assert(myPhysDevice->numPresentModes);

    myPhysDevice->presentModes = malloc(myPhysDevice->numPresentModes * sizeof(myPhysDevice->presentModes[0]));
    res = vkGetPhysicalDeviceSurfacePresentModesKHR(vulkanPhysDevice, surface, &myPhysDevice->numPresentModes, myPhysDevice->presentModes);
    CHECK_VK_RESULT(res, "vkGetPhysicalDeviceSurfacePresentModesKHR (2)");

    LOG_DEBUGf("Num presentation modes: [%u]", myPhysDevice->numPresentModes);

    vkGetPhysicalDeviceMemoryProperties(vulkanPhysDevice, &myPhysDevice->memProps);

    LOG_DEBUGf("Num memory types: [%u]", myPhysDevice->memProps.memoryTypeCount);

    for (u32 mt = 0; mt < myPhysDevice->memProps.memoryTypeCount; mt++) {
      char buf[256] = {0};
      StringifyMemoryProperty(myPhysDevice->memProps.memoryTypes[mt].propertyFlags, buf);

      LOG_DEBUGf("[%-4u]: flags [%-4u] heap [%-4u], [%s]", mt,
        myPhysDevice->memProps.memoryTypes[mt].propertyFlags,
        myPhysDevice->memProps.memoryTypes[mt].heapIndex,
        buf
      );
    }

    LOG_DEBUGf("Num heap types: [%u]", myPhysDevice->memProps.memoryHeapCount);

    vkGetPhysicalDeviceFeatures(myPhysDevice->physDevice, &myPhysDevice->features);
    myPhysDevice->depthFormat = FindDepthFormat(vulkanPhysDevice);
  }

  self.deviceIdx = UINT32_MAX;

  return self;
}

u32 physicalDevices_selectDevice(PhysicalDevices* self, VkQueueFlags requiredQueueType, bool supportsPresent) {
  for (u32 i = 0; i < self->numDevices; i++) {
    const PhysicalDevice* myPhysDevice = &self->devices[i];

    for (u32 j = 0; j < myPhysDevice->numQFamilies; j++) {
      if ((myPhysDevice->qFamilyProps[j].queueFlags & requiredQueueType) && myPhysDevice->qSupportsPresent[j] == supportsPresent) {
        self->deviceIdx = i;
        LOG_DEBUGf("Using GFX device [%u] and queue family [%u]", self->deviceIdx, j);
        return j;
      }
    }
  }

  LOG_ERRORf("Required queue type [%u] and supports present [%u] not found", requiredQueueType, supportsPresent);
}

const PhysicalDevice* physicalDevices_selected(const PhysicalDevices* self) {
  if (self->deviceIdx == UINT32_MAX)
    LOG_ERROR("A physical device has not been selected");

  return &self->devices[self->deviceIdx];
}

void physicalDevices_destroy(PhysicalDevices* self) {
  for (u32 i = 0; i < self->numDevices; i++) {
    PhysicalDevice* myPhysDevice = &self->devices[i];
    free(myPhysDevice->presentModes);
    free(myPhysDevice->surfaceFormats);
    free(myPhysDevice->qSupportsPresent);
    free(myPhysDevice->qFamilyProps);
    free(myPhysDevice->extensions);
  }

  free(self->devices);
}

