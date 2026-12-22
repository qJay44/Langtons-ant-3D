#include "core.h"
#include <ctype.h>

#include "../utils_vk.h"
#include "texture.h"
#include "stb/stb_image.h"
#include "renderer/vk/core/buffer_and_memory.h"
#include "renderer/vk/wrappers_vk.h"

#ifdef NDEBUG
static const bool ENABLED_VALIDION_LAYERS = false;
#else
static const bool ENABLED_VALIDION_LAYERS = true;
#endif

VKAPI_ATTR VkBool32 VKAPI_CALL _debugCallback(
  VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
  VkDebugUtilsMessageTypeFlagsEXT messageType,
  const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
  void* pUserData
) {
  (void)pUserData;

  const char* msg = pCallbackData->pMessage;
  char finalMessage[1 << 13];
  size_t i = 0;
  bool isWordStart = true;

  while (*msg) {
    if (isWordStart) {
      const char* color = NULL;

      if      (strncmp(msg, "VK_", 3) == 0) color = _LOG_CLR_LIGHT_MAGENTA;
      else if (strncmp(msg, "Vk" , 2) == 0) color = _LOG_CLR_LIGHT_YELLOW;
      else if (strncmp(msg, "vk" , 2) == 0) color = _LOG_CLR_LIGHT_GREEN;

      if (color) {
        const char* end = msg;
        while (*end && (isalnum((byte)*end) || *end == '_' || *end == '(' || *end == ')'))
          end++;

        int len = (int)(end - msg);

        snprintf(finalMessage + i, sizeof(finalMessage) - i, "%s%.*s" _LOG_CLR_RESET, color, len, msg);
        msg = end;
        isWordStart = false;
        i += strlen(color) + len + strlen(_LOG_CLR_RESET);
        continue;
      }
    }

    finalMessage[i++] = *msg;
    isWordStart = !(isalnum((byte)*msg) || *msg == '_');
    msg++;
  }

  finalMessage[i] = '\0';

  char typeStr[256];
  snprintf(typeStr, sizeof(typeStr), _LOG_CLR_LIGHT_GRAY "%s" _LOG_CLR_RESET, string_VkDebugUtilsMessageTypeFlagBitsEXT(messageType));

  switch (messageSeverity) {
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
      _LOG_PRINTf(_LOG_CLR_WHITE, "VULKAN", "Type: [%s], Message: [%s]\n", typeStr, finalMessage);
      break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
      _LOG_PRINTf(_LOG_CLR_LIGHT_YELLOW, "VULKAN", "Type: [%s], Message: [%s]\n", typeStr, finalMessage);
      break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
      _LOG_PRINTf(_LOG_CLR_LIGHT_RED, "VULKAN", "Type: [%s], Message: [%s]\n", typeStr, finalMessage);
      break;
    default:
      LOG_WARNINGf("Unhandled message severity: [%s]", string_VkDebugUtilsMessageSeverityFlagBitsEXT(messageSeverity));
      break;
  }

  return VK_FALSE;
}

static u32 ChooseNumImages(const VkSurfaceCapabilitiesKHR* capabilities) {
  u32 requestedNumImages = capabilities->minImageCount + 1;
  u32 finalNumImages = requestedNumImages;

  if (capabilities->maxImageCount > 0 && requestedNumImages > capabilities->maxImageCount)
    finalNumImages = capabilities->maxImageCount;

  return finalNumImages;
}

static VkPresentModeKHR ChoosePresentMode(const VkPresentModeKHR* presentModes, u32 numPresentModes) {
  for (u32 i = 0; i < numPresentModes; i++)
    if (presentModes[i] == VK_PRESENT_MODE_IMMEDIATE_KHR)
      return presentModes[i];
  return VK_PRESENT_MODE_FIFO_KHR; // Always supported
}

static VkExtent2D ChooseSwapExtent(const VkSurfaceCapabilitiesKHR* capabilities, VkExtent2D windowExtent) {
  if (capabilities->currentExtent.width != UINT32_MAX) {
    return capabilities->currentExtent;
  } else {
    VkExtent2D actualExtent = windowExtent;

    actualExtent.width = MAX(capabilities->minImageExtent.width,
        MIN(capabilities->maxImageExtent.width, actualExtent.width));

    actualExtent.height = MAX(capabilities->minImageExtent.height,
        MIN(capabilities->maxImageExtent.height, actualExtent.height));

    return actualExtent;
  }
}

static VkSurfaceFormatKHR ChooseSurfaceFormatAndColorSpace(const VkSurfaceFormatKHR* surfaceFormats, u32 numSurfaceFormats) {
  for (u32 i = 0; i < numSurfaceFormats; i++)
    if (surfaceFormats[i].format == VK_FORMAT_B8G8R8A8_SRGB && surfaceFormats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
      return surfaceFormats[i];
  return surfaceFormats[0];
}

static void Core_populateInstanceVersion(Core* self) {
  VkResult res = vkEnumerateInstanceVersion(&self->instanceVersion.packed);
  CHECK_VK_RESULT(res, "vkEnumerateInstanceVersion");

  self->instanceVersion.major = VK_API_VERSION_MAJOR(self->instanceVersion.packed);
  self->instanceVersion.minor = VK_API_VERSION_MINOR(self->instanceVersion.packed);
  self->instanceVersion.patch = VK_API_VERSION_PATCH(self->instanceVersion.packed);

  LOG_DEBUGf("Vulkan loader supports version: %d.%d.%d", self->instanceVersion.major, self->instanceVersion.minor, self->instanceVersion.patch);
}

static void Core_createInstance(Core* self, const char* appName) {
  Core_populateInstanceVersion(self);

  const char* layers[] = {
    "VK_LAYER_KHRONOS_validation",
  };

  u32 glfwExtensionsCount = 0;
  const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionsCount);

  size_t nextExtensionIdx = 0;
  const char* extensions[256] = {0};

  for (u32 i = 0; i < glfwExtensionsCount; i++)
    extensions[nextExtensionIdx++] = glfwExtensions[i];

  if (ENABLED_VALIDION_LAYERS)
    extensions[nextExtensionIdx++] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;

  LOG_DEBUG("Using extensions:");
  for (size_t i = 0; i < nextExtensionIdx; i++)
    LOG_DEBUGf("\t[%s]", extensions[i]);

  VkApplicationInfo appInfo = {
    .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
    .pNext = NULL,
    .pApplicationName = appName,
    .applicationVersion = VK_MAKE_API_VERSION(0, 1, 0, 0),
    .pEngineName = "Langton's ant 3D",
    .engineVersion = VK_MAKE_API_VERSION(0, 1, 0, 0),
    .apiVersion = VK_MAKE_API_VERSION(0, self->instanceVersion.major, self->instanceVersion.minor, 0),
  };

  VkInstanceCreateInfo createInfo = {
    .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
    .pNext = NULL,
    .flags = 0,
    .pApplicationInfo = &appInfo,
    .enabledLayerCount = 0,
    .ppEnabledLayerNames = NULL,
    .enabledExtensionCount = nextExtensionIdx,
    .ppEnabledExtensionNames = extensions,
  };

  if (ENABLED_VALIDION_LAYERS) {
    createInfo.enabledLayerCount = 1;
    createInfo.ppEnabledLayerNames = layers;
  }

  VkResult res = vkCreateInstance(&createInfo, NULL, &self->instance);
  CHECK_VK_RESULT(res, "vkCreateInstance");
  LOG_DEBUG("Created instance");
}

static void Core_createDebugMessageCallback(Core* self) {
  if (!ENABLED_VALIDION_LAYERS)
    return;

  VkDebugUtilsMessengerCreateInfoEXT createInfo = {
    .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
    .pNext = NULL,
    .flags = 0,
    .messageSeverity =
      // VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
      // VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT |
      VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
      VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,

    .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                   VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                   VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,

    .pfnUserCallback = _debugCallback,
    .pUserData = NULL,
  };

  PFN_vkCreateDebugUtilsMessengerEXT func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(self->instance, "vkCreateDebugUtilsMessengerEXT");
  VkResult res = func ? func(self->instance, &createInfo, NULL, &self->debugMessenger) : VK_ERROR_EXTENSION_NOT_PRESENT;
  CHECK_VK_RESULT(res, "Failed to set up debug messenger");
  LOG_DEBUG("Created debug utils");
}

static void Core_createSurface(Core* self, GLFWwindow* window) {
  VkResult res = glfwCreateWindowSurface(self->instance, window, NULL, &self->surface);
  CHECK_VK_RESULT(res, "createSurface] Can't create GLFW window surface");
  LOG_DEBUG("Created GLFW window surface");
}

static void Core_createPhysicalDevices(Core* self) {
  self->physDevices = physicalDevices_create(self->instance, self->surface);
  self->queueFamily = physicalDevices_selectDevice(&self->physDevices, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT, true);
}

static void Core_createLogicalDevice(Core* self) {
  float qPriorities[] = {1.f};
  const PhysicalDevice* physDevice = physicalDevices_selected(&self->physDevices);

  VkDeviceQueueCreateInfo qCreateInfo = {
    .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
    .pNext = NULL,
    .flags = 0,
    .queueFamilyIndex = self->queueFamily,
    .queueCount = 1,
    .pQueuePriorities = &qPriorities[0],
  };

  u32 nextDeivceExtensionIdx = 2;
  const char* deviceExtensions[256] = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME,
    VK_KHR_SHADER_DRAW_PARAMETERS_EXTENSION_NAME,
  };

  bool deviceSupportsDynamicRendering = physicalDevice_isExtensionSupported(physDevice, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME);
  bool instance_is_1_3_or_more = (self->instanceVersion.major >= 1 && self->instanceVersion.minor >= 3) || self->instanceVersion.major > 1;

  VkPhysicalDeviceVulkan12Features features12 = {0};
  features12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;

  VkPhysicalDeviceVulkan13Features features13 = {0};
  features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;

  VkPhysicalDeviceDynamicRenderingFeaturesKHR dynamicRenderingFeaturesKHR = {0};
  dynamicRenderingFeaturesKHR.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR;

  VkPhysicalDeviceSynchronization2FeaturesKHR sync2FeaturesKHR = {0};
  sync2FeaturesKHR.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES_KHR;

  if (instance_is_1_3_or_more && deviceSupportsDynamicRendering) {
    LOG_DEBUG("The Vulkan instance and device support dynamic rendering as a core feature");

    features13.synchronization2 = VK_TRUE;
    features13.dynamicRendering = VK_TRUE;
    features13.pNext = NULL;

    features12.pNext = &features13;
    features12.runtimeDescriptorArray = VK_TRUE;
    features12.descriptorIndexing = VK_TRUE;
    features12.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
    features12.bufferDeviceAddress = VK_TRUE;
    // features12.descriptorBindingPartiallyBound = VK_TRUE;
    // features12.descriptorBindingSampledImageUpdateAfterBind = VK_TRUE;
    // features12.descriptorBindingVariableDescriptorCount = VK_TRUE;
  } else if (self->instanceVersion.minor == 2 && deviceSupportsDynamicRendering) {
    LOG_DEBUG("The Vulkan instance and device support dynamic rendering as an extension feature");

    deviceExtensions[nextDeivceExtensionIdx++] = VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME;
    deviceExtensions[nextDeivceExtensionIdx++] = VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME;

    dynamicRenderingFeaturesKHR.dynamicRendering = VK_TRUE;

    sync2FeaturesKHR.synchronization2 = VK_TRUE;
    sync2FeaturesKHR.pNext = &dynamicRenderingFeaturesKHR;

    features12.pNext = &sync2FeaturesKHR;
    features12.runtimeDescriptorArray = VK_TRUE;
    features12.descriptorIndexing = VK_TRUE;
    features12.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
    features12.bufferDeviceAddress = VK_TRUE;
    // features12.descriptorBindingPartiallyBound = VK_TRUE;
    // features12.descriptorBindingSampledImageUpdateAfterBind = VK_TRUE;
    // features12.descriptorBindingVariableDescriptorCount = VK_TRUE;
  } else {
    LOG_ERROR("The system doesn't support dynamic rendering");
  }

  if (physDevice->features.geometryShader == VK_FALSE)
    LOG_ERROR("The Geometry Shader is not supported");

  if (physDevice->features.tessellationShader == VK_FALSE)
    LOG_ERROR("The Tessellation Shader is not supported");

  VkPhysicalDeviceFeatures deviceFeatures = {0};
  deviceFeatures.geometryShader = VK_TRUE;
  deviceFeatures.tessellationShader = VK_TRUE;
  deviceFeatures.multiDrawIndirect = VK_TRUE;

  VkDeviceCreateInfo deviceCreateInfo = {
    .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
    .pNext = &features12,
    .flags = 0,
    .queueCreateInfoCount = 1,
    .pQueueCreateInfos = &qCreateInfo,
    .enabledLayerCount = 0,      // DEPRECATED
    .ppEnabledLayerNames = NULL, // DEPRECATED
    .enabledExtensionCount = nextDeivceExtensionIdx,
    .ppEnabledExtensionNames = deviceExtensions,
    .pEnabledFeatures = &deviceFeatures,
  };

  VkResult res = vkCreateDevice(physDevice->physDevice, &deviceCreateInfo, NULL, &self->device);
  CHECK_VK_RESULT(res, "vkCreateDevice");
  LOG_DEBUG("Created logical device");
}

static void Core_createSwapchain(Core* self, VkExtent2D windowExtent) {
  const PhysicalDevice* physDevice = physicalDevices_selected(&self->physDevices);
  u32 numImages = ChooseNumImages(&physDevice->surfaceCaps);
  VkPresentModeKHR presentMode = ChoosePresentMode(physDevice->presentModes, physDevice->numPresentModes);
  VkExtent2D swapchainExtent = ChooseSwapExtent(&physDevice->surfaceCaps, windowExtent);

  VkImageUsageFlags imageUsage =
    VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
    VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
    VK_IMAGE_USAGE_TRANSFER_DST_BIT;

  self->swapchainSurfaceFormat = ChooseSurfaceFormatAndColorSpace(physDevice->surfaceFormats, physDevice->numSurfaceFormats);

  VkSwapchainCreateInfoKHR swapchainCreateInfo = {
    .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
    .surface = self->surface,
    .minImageCount = numImages,
    .imageFormat = self->swapchainSurfaceFormat.format,
    .imageColorSpace = self->swapchainSurfaceFormat.colorSpace,
    .imageExtent = swapchainExtent,
    .imageArrayLayers = 1,
    .imageUsage = imageUsage,
    .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
    .queueFamilyIndexCount = 1,
    .pQueueFamilyIndices = &self->queueFamily,
    .preTransform = physDevice->surfaceCaps.currentTransform,
    .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
    .presentMode = presentMode,
    .clipped = VK_TRUE,
    .oldSwapchain = VK_NULL_HANDLE,
  };

  VkResult res = vkCreateSwapchainKHR(self->device, &swapchainCreateInfo, NULL, &self->swapchain);
  CHECK_VK_RESULT(res, "vkCreateSwapchainKHR");
  LOG_DEBUG("Created swapchain");

  res = vkGetSwapchainImagesKHR(self->device, self->swapchain, &self->numSwapchainImages, NULL);
  CHECK_VK_RESULT(res, "vkGetSwapchainImagesKHR (1)");
  assert(numImages == self->numSwapchainImages);
  LOG_DEBUGf("Num images: [%u]", self->numSwapchainImages);

  VkImage* images = malloc(self->numSwapchainImages * sizeof(VkImage));
  self->swapchainImages = malloc(self->numSwapchainImages * sizeof(self->swapchainImages[0]));
  res = vkGetSwapchainImagesKHR(self->device, self->swapchain, &self->numSwapchainImages, images);
  CHECK_VK_RESULT(res, "vkGetSwapchainImagesKHR (2)");

  for (u32 i = 0; i < self->numSwapchainImages; i++) {
    self->swapchainImages[i] = baseImage_create(VK_IMAGE_LAYOUT_UNDEFINED, self->swapchainSurfaceFormat.format, true);
    self->swapchainImages[i].image = images[i];

    Texture dummy = {.core = self, .baseImage = self->swapchainImages[i]};
    TextureDescriptor desc = {
      .tex = &dummy,
      .format = self->swapchainSurfaceFormat.format,
      .aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT,
    };

    self->swapchainImages[i].imageView = wrappersVk_createImageView(self->device, 1, &desc);
    CORE_SET_OBJECT_NAME_FMT(self, VK_OBJECT_TYPE_IMAGE, self->swapchainImages[i].image, "%s:%i", "Swapchain image", i);
  }

  free(images);
}

static void Core_createCommandBufferPool(Core* self) {
  VkCommandPoolCreateInfo cmdPoolCreateInfo = {
    .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
    .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
    .queueFamilyIndex = self->queueFamily,
  };

  VkResult res = vkCreateCommandPool(self->device, &cmdPoolCreateInfo, NULL, &self->cmdBufPool);
  CHECK_VK_RESULT(res, "vkCreateCommandPool");
  LOG_DEBUG("Created command buffer pool");
}

static void Core_createQueue(Core* self) {
  self->queue = queue_create(self->device, self->swapchain, self->queueFamily, 0, self->numSwapchainImages);
}

static u32 Core_calcNumMipLevels(Core* self, VkFormat format, VkExtent3D extent) {
  VkFormatProperties formatProps = physicalDevice_getFormatProperties(physicalDevices_selected(&self->physDevices), format);
  u32 mipLevels = 1;

  if (formatProps.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)
    mipLevels = (u32)(floor(log2(MAX(extent.width, extent.height))) + 1);
  else
    LOG_WARNINGf("Format [%s] doesn't support linear filtering, so no mipmaps will be generated", string_VkFormat(format));

  return mipLevels;
}

static void Core_createImage(
  Core* self,
  VkImageUsageFlags usage,
  VkMemoryPropertyFlagBits propertyFlags,
  u32 mipLevels,
  const TextureDescriptor* desc
) {
  VkImageCreateInfo imgInfo = {
    .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
    .flags = desc->isCubemap ? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT : (VkImageCreateFlagBits)0,
    .imageType = desc->imgType,
    .format = desc->format,
    .extent = desc->imgExtent,
    .mipLevels = mipLevels,
    .arrayLayers = desc->isCubemap ? 6u : 1u,
    .samples = VK_SAMPLE_COUNT_1_BIT,
    .tiling = VK_IMAGE_TILING_OPTIMAL,
    .usage = usage,
    .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    .queueFamilyIndexCount = 0,
    .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
  };

  VkResult res = vkCreateImage(self->device, &imgInfo, NULL, &desc->tex->baseImage.image);
  CHECK_VK_RESULT(res, "vkCreateImage");

  VkMemoryRequirements memReqs = {0};
  vkGetImageMemoryRequirements(self->device, desc->tex->baseImage.image, &memReqs);

  const PhysicalDevice* physDevice = physicalDevices_selected(&self->physDevices);
  u32 memTypeIndex = utilsVk_GetMemoryTypeIndex(&physDevice->memProps, memReqs.memoryTypeBits, propertyFlags);

  VkMemoryAllocateInfo memAllocInfo = {
    .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
    .allocationSize = memReqs.size,
    .memoryTypeIndex = memTypeIndex,
  };
  res = vkAllocateMemory(self->device, &memAllocInfo, NULL, &desc->tex->mem);
  CHECK_VK_RESULT(res, "vkAllocateMemory");

  // Step 5: bind memory
  res = vkBindImageMemory(self->device, desc->tex->baseImage.image, desc->tex->mem, 0);
  CHECK_VK_RESULT(res, "vkBindImageMemory");

  CORE_SET_OBJECT_NAME(self, VK_OBJECT_TYPE_IMAGE, desc->tex->baseImage.image, desc->tex->baseImage.dbgName);
}

static void Core_transitionImageLayout(
  Core* self,
  Texture* tex,
  VkFormat format,
  u32 layerCount,
  u32 mipLevels,
  VkImageLayout oldLayout,
  VkImageLayout newLayout
) {
  wrappersVk_beginCommandBuffer(self->copyCmdBuf, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
  wrappersVk_imageMemBarrier(self->copyCmdBuf, tex->baseImage.image, format, layerCount, mipLevels, 0, oldLayout, newLayout);
  wrappersVk_endCommandBuffer(self->copyCmdBuf);
  core_submitCopyCommand(self);
}

static void Core_copyBufferToImage(Core* self, VkBuffer src, VkImage dst, VkExtent3D imgExtent, VkDeviceSize layerSize, u32 layerCount) {
  wrappersVk_beginCommandBuffer(self->copyCmdBuf, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

  VkBufferImageCopy* bufferImageCopys = malloc(layerCount * sizeof(VkBufferImageCopy));

  for (u32 i = 0; i < layerCount; i++) {
    bufferImageCopys[i] = (VkBufferImageCopy){
      .bufferOffset = i * layerSize,
      .bufferRowLength = 0,
      .bufferImageHeight = 0,
      .imageSubresource = {
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .mipLevel = 0,
        .baseArrayLayer = i,
        .layerCount = 1,
      },
      .imageOffset = {},
      .imageExtent = imgExtent,
    };
  }

  vkCmdCopyBufferToImage(self->copyCmdBuf, src, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, layerCount, bufferImageCopys);

  wrappersVk_endCommandBuffer(self->copyCmdBuf);
  core_submitCopyCommand(self);

  free(bufferImageCopys);
}

static void Core_generateMipmaps(
  Core* self,
  VkImage image,
  VkExtent3D extent,
  VkFormat format,
  u32 layerCount,
  u32 mipLevels
) {
  wrappersVk_beginCommandBuffer(self->copyCmdBuf, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

  s32 srcMipWidth = extent.width;
  s32 srcMipHeight = extent.height;
  VkImageLayout oldLayout, newLayout;

  for (u32 i = 1; i < mipLevels; i++) {
    oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    wrappersVk_imageMemBarrier(self->copyCmdBuf, image, format, layerCount, 1, i - 1, oldLayout, newLayout);

    s32 dstMipWidth  = srcMipWidth  > 1 ? srcMipWidth  >> 1 : 1;
    s32 dstMipHeight = srcMipHeight > 1 ? srcMipHeight >> 1 : 1;

    VkImageBlit blit = {
      .srcSubresource = {
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .mipLevel = i - 1,
        .baseArrayLayer = 0,
        .layerCount = 1,
      },
      .srcOffsets = {
        {0, 0, 0},                     // Minimum offset (0, 0, 0)
        {srcMipWidth, srcMipHeight, 1} // Maximum offset
      },
      .dstSubresource = {
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .mipLevel = i,
        .baseArrayLayer = 0,
        .layerCount = 1,
      },
      .dstOffsets = {
        {0, 0, 0},                     // Minimum offset (0, 0, 0)
        {dstMipWidth, dstMipHeight, 1} // Maximum offset
      },
    };

    vkCmdBlitImage(
      self->copyCmdBuf,
      image,
      VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, // just use [oldLayout] ?
      image,
      VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, // just use [newLayout] ?
      1,
      &blit,
      VK_FILTER_LINEAR
    );

    oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    wrappersVk_imageMemBarrier(self->copyCmdBuf, image, format, layerCount, 1, i - 1, oldLayout, newLayout);

    srcMipWidth = dstMipWidth;
    srcMipHeight = dstMipHeight;
  }
}

static void Core_updateTextureImage(Core* self, u32 mipLevels, const TextureDescriptor* desc) {
  u32 bytesPerPixel = utilsVk_GetBytesPerTexFormat(desc->format);
  u32 layerCount = desc->isCubemap ? 6u : 1u;
  VkDeviceSize layerSize = desc->imgExtent.width * desc->imgExtent.height * bytesPerPixel;
  VkDeviceSize imageSize = layerSize * layerCount;

  VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
  VkMemoryPropertyFlags properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

  const PhysicalDevice* physDevice = physicalDevices_selected(&self->physDevices);
  BufferAndMemory stagingTex = bufferAndMemory_create(self->device, &physDevice->memProps, imageSize, usage, properties);
  bufferAndMemory_update(&stagingTex, self->device, desc->pixels, imageSize);

  // 1. Transition the ENTIRE image (all layers, all mip levels) to TRANSFER_DST_OPTIMAL.
  // This prepares Mip 0 to recieve the copy and higher mip to be written to during vkCmdBlitImage.
  Core_transitionImageLayout(self, desc->tex, desc->format, layerCount, mipLevels, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

  // 2. Copy the stagin buffer into Mip Level 0 ONLY.
  // Inside [copyBufferToImage], ensure the VkBufferImageCopy subresource has mipLevel = 0.
  Core_copyBufferToImage(self, stagingTex.buffer, desc->tex->baseImage.image, desc->imgExtent, layerSize, layerCount);

  // 3. Generate mips. This will sequentially move mips to TRANSFER_SRC_OPTIMAL and finally to SHADER_READ_ONLY_OPTIMAL.
  if (mipLevels > 1)
    Core_generateMipmaps(self, desc->tex->baseImage.image, desc->imgExtent, desc->format, layerCount, mipLevels);
  else
    Core_transitionImageLayout(self, desc->tex, desc->format, layerCount, mipLevels, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

  bufferAndMemory_destroy(&stagingTex, self->device);
}

static void Core_createDepthResources(Core* self) {
  self->depthImages = malloc(self->numSwapchainImages * sizeof(self->depthImages[0]));

  VkExtent2D windowExtent = utilsVk_GetWindowExtent(self->window);
  VkExtent3D depthExtent = {
    .width = windowExtent.width,
    .height = windowExtent.height,
    .depth = 1
  };

  const PhysicalDevice* physDevice = physicalDevices_selected(&self->physDevices);
  VkFormat depthFormat = physDevice->depthFormat;
  VkImageUsageFlagBits usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
  VkMemoryPropertyFlagBits propertyFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
  VkImageLayout oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  VkImageLayout newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
  u32 mipLevels = 1;

  for (u32 i = 0; i < self->numSwapchainImages; i++) {
    self->depthImages[i] = texture_create(self); // Maybe make textures pointer only
    TextureDescriptor desc = {
      .tex = &self->depthImages[i],
      .imgType = VK_IMAGE_TYPE_2D,
      .imgExtent = depthExtent,
      .format = depthFormat,
      .aspectFlags = VK_IMAGE_ASPECT_DEPTH_BIT,
    };

    Core_createImage(self, usage, propertyFlags, mipLevels, &desc);
    Core_transitionImageLayout(self, desc.tex, depthFormat, 1, mipLevels, oldLayout, newLayout);
    desc.tex->baseImage.imageView = wrappersVk_createImageView(self->device, mipLevels, &desc);
  }
}

static u32 Core_createTextureImageFromData(Core* self, const TextureDescriptor* desc) {
  VkImageUsageFlags usage = (VkImageUsageFlags)(
    VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
    VK_IMAGE_USAGE_TRANSFER_DST_BIT |
    VK_IMAGE_USAGE_SAMPLED_BIT);

  VkMemoryPropertyFlagBits propertyFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
  u32 mipLevels = Core_calcNumMipLevels(self, desc->format, desc->imgExtent);

  Core_createImage(self, usage, propertyFlags, mipLevels, desc);
  Core_updateTextureImage(self, mipLevels, desc);

  return mipLevels;
}

static void Core_destroyDepthResources(Core* self) {
  for (u32 i = 0; i < self->numSwapchainImages; i++)
    texture_destroy(&self->depthImages[i]);
  free(self->depthImages);
  LOG_DEBUGf("Destroyed [%u] depth resources", self->numSwapchainImages);
}

static void Core_destroyQueue(Core* self) {
  queue_destroy(&self->queue);
  LOG_DEBUG("Destroyed queue");
}

static void Core_destroyCommandBufferPool(Core* self) {
  vkDestroyCommandPool(self->device, self->cmdBufPool, NULL);
  LOG_DEBUG("Destroyed command buffer pool");
}

static void Core_destroySwapchain(Core* self) {
  for (u32 i = 0; i < self->numSwapchainImages; i++)
    baseImage_destroy(&self->swapchainImages[i], self->device);
  vkDestroySwapchainKHR(self->device, self->swapchain, NULL);
  free(self->swapchainImages);
  LOG_DEBUGf("Destroyed [%u] swapchain images and swapchain", self->numSwapchainImages);
}

static void Core_destroyLogicalDevice(Core* self) {
  vkDestroyDevice(self->device, NULL);
  LOG_DEBUG("Destroyed logical device");
}

static void Core_destroyPhysicalDevices(Core* self) {
  physicalDevices_destroy(&self->physDevices);
  LOG_DEBUG("Destroyed physical devices");
}

static void Core_destroySurface(Core* self) {
  PFN_vkDestroySurfaceKHR func = (PFN_vkDestroySurfaceKHR)vkGetInstanceProcAddr(self->instance, "vkDestroySurfaceKHR");
  if (!func)
    LOG_ERROR("Can't find address of the \"vkDestroySurfaceKHR\" function");

  func(self->instance, self->surface, NULL);
  LOG_DEBUG("Destroyed surface");
}

static void Core_destroyDebugMessageCallback(Core* self) {
  if (!ENABLED_VALIDION_LAYERS)
    return;

  PFN_vkDestroyDebugUtilsMessengerEXT func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(self->instance, "vkDestroyDebugUtilsMessengerEXT");
  if (!func)
    LOG_ERROR("Can't find address of the \"vkDestroyDebugUtilsMessengerEXT\" function");

  func(self->instance, self->debugMessenger, NULL);
  LOG_DEBUG("Destroyed debug messenger");
}

static void Core_destroyInstance(Core* self) {
  vkDestroyInstance(self->instance, NULL);
  LOG_DEBUG("Destroyed instance");
}

Core* core_create(const char* appName, GLFWwindow *window) {
  Core* self = malloc(sizeof(Core));
  self->window = window;

  Core_createInstance(self, appName);
  Core_createDebugMessageCallback(self);
  Core_createSurface(self, window);
  Core_createPhysicalDevices(self);
  Core_createLogicalDevice(self);
  Core_createSwapchain(self, utilsVk_GetWindowExtent(window));
  Core_createCommandBufferPool(self);
  Core_createQueue(self);

  self->copyCmdBuf = core_allocateCommandBuffer(self);

  Core_createDepthResources(self);

  return self;
}

VkCommandBuffer* core_allocateCommandBuffersNamed(Core* self, u32 count, const char* name) {
  VkCommandBuffer* cmdBufs = malloc(count * sizeof(VkCommandBuffer));
  assert(cmdBufs);

  VkCommandBufferAllocateInfo cmdBufAllocInfo = {
    .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
    .commandPool = self->cmdBufPool,
    .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
    .commandBufferCount = count,
  };

  VkResult res = vkAllocateCommandBuffers(self->device, &cmdBufAllocInfo, cmdBufs);
  CHECK_VK_RESULT(res, "vkCreateImageView");

  for (u32 i = 0; i < count; i++)
    CORE_SET_OBJECT_NAME_FMT(self, VK_OBJECT_TYPE_COMMAND_BUFFER, cmdBufs[i], "%s: %u",  name, i);

  LOG_DEBUGf("Command buffers allocated: [%u]", count);

  return cmdBufs;
}

VkCommandBuffer* core_allocateCommandBuffers(Core* self, u32 count) {
  return core_allocateCommandBuffersNamed(self, count, "");
}

VkCommandBuffer core_allocateCommandBufferNamed(Core* self, const char* name) {
  VkCommandBuffer cmdBuf;

  VkCommandBufferAllocateInfo cmdBufAllocInfo = {
    .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
    .commandPool = self->cmdBufPool,
    .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
    .commandBufferCount = 1,
  };

  VkResult res = vkAllocateCommandBuffers(self->device, &cmdBufAllocInfo, &cmdBuf);
  CHECK_VK_RESULT(res, "vkCreateImageView");

  CORE_SET_OBJECT_NAME_FMT(self, VK_OBJECT_TYPE_COMMAND_BUFFER, cmdBuf, "%s: (single)",  name);

  LOG_DEBUG("Allocated a single command buffer");

  return cmdBuf;
}

VkCommandBuffer core_allocateCommandBuffer(Core* self) {
  return core_allocateCommandBufferNamed(self, "");
}

void core_freeCommandBuffers(Core* self, VkCommandBuffer* cmdBufs, u32 count) {
  assert(cmdBufs);
  queue_waitIdle(&self->queue);
  vkFreeCommandBuffers(self->device, self->cmdBufPool, count, cmdBufs);
  free(cmdBufs);
  LOG_DEBUGf("Command buffers freed: [%u]", count);
}

void core_freeCommandBuffer(Core* self, VkCommandBuffer cmdBuf) {
  queue_waitIdle(&self->queue);
  vkFreeCommandBuffers(self->device, self->cmdBufPool, 1, &cmdBuf);
  LOG_DEBUG("Freed single command buffer");
}

void core_submitCopyCommand(Core* self) {
  queue_submitSync(&self->queue, self->copyCmdBuf);
  queue_waitIdle(&self->queue);
}

BufferAndMemory* core_createUniformBufferPerImage(Core* self, size_t size) {
  const PhysicalDevice* physDevice = physicalDevices_selected(&self->physDevices);
  u32 maxUniformBufferRange = physDevice->devProps.limits.maxUniformBufferRange;
  if (size > maxUniformBufferRange)
    LOG_ERRORf("Requested uniform buffer size [%zu] exceeds the device limit [%u]", size, maxUniformBufferRange);

  BufferAndMemory* bams = malloc(self->numSwapchainImages * sizeof(BufferAndMemory));
  VkBufferUsageFlags usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
  VkMemoryPropertyFlags memProps = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

  for (u32 i = 0; i < self->numSwapchainImages; i++)
    bams[i] = bufferAndMemory_create(self->device, &physDevice->memProps, size, usage, memProps);

  return bams;
}

VkDescriptorPool core_createDescriptorPool(
  Core* self,
  u32 textureCount,
  u32 uniformBufferCount,
  u32 maxSets
) {
  VkDescriptorPoolSize poolSizes[2];
  u32 count = 0;

  if (textureCount)
    poolSizes[count++] = (VkDescriptorPoolSize){
      .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
      .descriptorCount = textureCount,
    };

  if (uniformBufferCount)
    poolSizes[count++] = (VkDescriptorPoolSize){
      .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
      .descriptorCount = uniformBufferCount,
    };

  VkDescriptorPoolCreateInfo poolInfo = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
    .maxSets = maxSets,
    .poolSizeCount = count,
    .pPoolSizes = count ? poolSizes : NULL,
  };

  VkDescriptorPool ret;
  VkResult res = vkCreateDescriptorPool(self->device, &poolInfo, NULL, &ret);
  CHECK_VK_RESULT(res, "vkCreateDescriptorPool");

  return ret;
}

VkDescriptorSetLayout core_createDescriptorSetLayout(Core* self, const VkDescriptorSetLayoutBinding* layoutBindings, u32 numLayoutBindings) {
  VkDescriptorSetLayoutCreateInfo layoutInfo = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
    .flags = 0, // Must be zero
    .bindingCount = numLayoutBindings,
    .pBindings = layoutBindings,
  };

  VkDescriptorSetLayout ret;
  VkResult res = vkCreateDescriptorSetLayout(self->device, &layoutInfo, NULL, &ret);
  CHECK_VK_RESULT(res, "vkCreateDescriptorSetLayout");

  return ret;
}

void core_createTextureFromData(Core* self, const TextureDescriptor* desc) {
  u32 mipLevels = Core_createTextureImageFromData(self, desc);
  if (!desc->genMipmaps)
    mipLevels = 1;

  desc->tex->baseImage.imageView = wrappersVk_createImageView(self->device, mipLevels, desc);
  desc->tex->sampler = wrappersVk_createTextureSampler(self->device, desc);

  LOG_DEBUG("Created texture from data");
}

void core_createTextureFromFile(Core* self, const char* path, TextureDescriptor* desc) {
  int imageWidth = 0;
  int imageHeight = 0;
  int imageChannels = 0;

  stbi_set_flip_vertically_on_load(true);

  // Step 1: load the image pixels
  stbi_uc* pixels = stbi_load(path, &imageWidth, &imageHeight, &imageChannels, STBI_rgb_alpha);
  if (!pixels)
    LOG_ERRORf("Can't load [%s]", path);

  VkExtent3D imageExtent = {
    .width  = (u32)(imageWidth),
    .height = (u32)(imageHeight),
    .depth  = 1,
  };
  desc->imgExtent = imageExtent;
  desc->aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;

  u32 mipLevels = Core_createTextureImageFromData(self, desc);

  stbi_image_free(pixels);

  desc->tex->baseImage.imageView = wrappersVk_createImageView(self->device, mipLevels, desc);
  desc->tex->sampler = wrappersVk_createTextureSampler(self->device, desc);

  LOG_DEBUGf("Created texture from [%s]", path);
}

void core_createTextureEmpty(
  Core* self,
  VkImageUsageFlags usage,
  const TextureDescriptor* desc
) {
  VkMemoryPropertyFlagBits propertyFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
  u32 mipLevels = 1;
  Core_createImage(self, usage, propertyFlags, mipLevels, desc);
  desc->tex->baseImage.imageView = wrappersVk_createImageView(self->device, mipLevels, desc);

  if (usage & VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) {
    VkImageLayout oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VkImageLayout newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    Core_transitionImageLayout(self,desc->tex, desc->format, 1, mipLevels, oldLayout, newLayout);
    desc->tex->baseImage.layout = newLayout;
  } else {
    desc->tex->sampler = wrappersVk_createTextureSampler(self->device, desc);
  }

  LOG_DEBUGf("Created [%s] [%ux%ux%u] texture", string_VkImageType(desc->imgType), desc->imgExtent.width, desc->imgExtent.height, desc->imgExtent.depth);
}

void core_beginDynamicRendering(
  Core* self,
  VkCommandBuffer cmdBuf,
  VkImageView imageView,
  VkImageView depthView,
  VkClearValue* clearColor,
  VkClearValue* clearDepth
) {
  bool useColor = imageView != VK_NULL_HANDLE;
  bool useDepth = depthView != VK_NULL_HANDLE;

  VkRenderingAttachmentInfoKHR colorAttachment = {
    .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR,
    .imageView = imageView,
    .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
    .resolveMode = VK_RESOLVE_MODE_NONE,
    .resolveImageView = VK_NULL_HANDLE,
    .resolveImageLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    .loadOp = clearColor ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
    .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
    .clearValue = clearColor ? *clearColor : (VkClearValue){{{0}}},
  };

  VkRenderingAttachmentInfoKHR depthAttachment = {
    .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR,
    .imageView = depthView,
    .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
    .resolveMode = VK_RESOLVE_MODE_NONE,
    .resolveImageView = VK_NULL_HANDLE,
    .resolveImageLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    .loadOp = clearDepth ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
    .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
    .clearValue = clearDepth ? *clearDepth : (VkClearValue){{{0}}},
  };

  VkRenderingInfoKHR renderingInfo = {
    .sType = VK_STRUCTURE_TYPE_RENDERING_INFO_KHR,
    .renderArea = {{0, 0}, utilsVk_GetWindowExtent(self->window)},
    .layerCount = 1,
    .colorAttachmentCount = 1,
    .pColorAttachments = useColor ? &colorAttachment : NULL,
    .pDepthAttachment = useDepth ? &depthAttachment : NULL,
    .pStencilAttachment = NULL,
  };

  VkExtent2D winExtent = utilsVk_GetWindowExtent(self->window);

  VkViewport viewport = {
    .x = 0.f,
    .y = (float)(winExtent.height),
    .width = (float)(winExtent.width),
    .height = -(float)(winExtent.height),
    .minDepth = 0.f,
    .maxDepth = 1.f,
  };

  VkRect2D scissor = {
    .offset = {0},
    .extent = winExtent,
  };

  vkCmdBeginRendering(cmdBuf, &renderingInfo);
  vkCmdSetViewport(cmdBuf, 0, 1, &viewport);
  vkCmdSetScissor(cmdBuf, 0, 1, &scissor);
}

void core_endDynamicRendering(Core* self, VkCommandBuffer cmdBuf) {
  (void)self,
  vkCmdEndRendering(cmdBuf);
}

void core_recreateSwapchain(Core* self) {
  int width = 0, height = 0;
  glfwGetFramebufferSize(self->window, &width, &height);

  while (!width || !height) {
    glfwWaitEvents();
    glfwGetFramebufferSize(self->window, &width, &height);
  }

  VkExtent2D extent = {
    .width = width,
    .height = height,
  };

  u32 prevNumImages = self->numSwapchainImages;

  vkDeviceWaitIdle(self->device);

  LOG_DEBUG("---------------------------------------- Vulkan Swapchian recreation ---------------------------------------");

  Core_destroySwapchain(self);
  Core_createSwapchain(self, extent);

  Core_destroyQueue(self);
  Core_createQueue(self);

  if (prevNumImages != self->numSwapchainImages)
    LOG_ERRORf("Previous number of images [%u] is different from the new one [%u].\nNow go reallocate everything related to the number of images", prevNumImages, self->numSwapchainImages);
}

void core_destroy(Core *self) {
  core_freeCommandBuffer(self, self->copyCmdBuf);

  Core_destroyDepthResources(self);
  Core_destroyQueue(self);
  Core_destroyCommandBufferPool(self);
  Core_destroySwapchain(self);
  Core_destroyLogicalDevice(self);
  Core_destroyPhysicalDevices(self);
  Core_destroySurface(self);
  Core_destroyDebugMessageCallback(self);
  Core_destroyInstance(self);

  LOG_DEBUG("Destroyed all Core resources");
}

void _core_setObjectName(Core* self, VkObjectType objType, u64 objHandle, const char* name) {
  static PFN_vkSetDebugUtilsObjectNameEXT pfnSetName = NULL;

  if (!pfnSetName) {
    pfnSetName = (PFN_vkSetDebugUtilsObjectNameEXT)vkGetInstanceProcAddr(self->instance, "vkSetDebugUtilsObjectNameEXT");
    if (!pfnSetName)
      return;
  }

  VkDebugUtilsObjectNameInfoEXT nameInfo = {
    .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT,
    .objectType = objType,
    .objectHandle = objHandle,
    .pObjectName = name,
  };

  pfnSetName(self->device, &nameInfo);
}

