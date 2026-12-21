#ifndef CORE_H
#define CORE_H

#include "physical_devices.h"
#include "base_image.h"
#include "queue.h"
#include "renderer/vk/core/buffer_and_memory.h"

typedef struct GLFWwindow GLFWwindow;
typedef struct Texture Texture;
typedef struct TextureDescriptor TextureDescriptor;

typedef struct Core {
  struct {
    u32 packed;
    u8 major;
    u8 minor;
    u8 patch;
  } instanceVersion;

  GLFWwindow* window;
  VkInstance instance;
  VkDebugUtilsMessengerEXT debugMessenger;
  VkSurfaceKHR surface;
  PhysicalDevices physDevices;
  u32 queueFamily;
  VkDevice device;
  VkSurfaceFormatKHR swapchainSurfaceFormat;
  VkSwapchainKHR swapchain;
  VkCommandPool cmdBufPool;
  Queue queue;
  VkCommandBuffer copyCmdBuf;

  u32 numSwapchainImages;
  BaseImage* swapchainImages;
  Texture* depthImages;
} Core;

Core* core_create(const char* appName, GLFWwindow* window);
VkCommandBuffer* core_allocateCommandBuffersNamed(Core* self, u32 count, const char* name);
VkCommandBuffer* core_allocateCommandBuffers(Core* self, u32 count);
VkCommandBuffer core_allocateCommandBufferNamed(Core* self, const char* name);
VkCommandBuffer core_allocateCommandBuffer(Core* self);
void core_freeCommandBuffers(Core* self, VkCommandBuffer* cmdBufs, u32 count);
void core_freeCommandBuffer(Core* self, VkCommandBuffer cmdBuf);
void core_submitCopyCommand(Core* self);
BufferAndMemory* core_createUniformBufferPerImage(Core* self, size_t size);

VkDescriptorPool core_createDescriptorPool(
  Core* self,
  u32 textureCount,
  u32 uniformBufferCount,
  u32 maxSets
);

VkDescriptorSetLayout core_createDescriptorSetLayout(
  Core* self,
  const VkDescriptorSetLayoutBinding* layoutBindings,
  u32 numLayoutBindings
);

void core_createTextureFromData(Core* self, const TextureDescriptor* desc);

void core_createTextureFromFile(
  Core* self,
  const char* path,
  TextureDescriptor* desc
);

void core_createTextureEmpty(
  Core* self,
  VkImageUsageFlags usage,
  const TextureDescriptor* desc
);

void core_beginDynamicRendering(
  Core* self,
  VkCommandBuffer cmdBuf,
  VkImageView imageView,
  VkImageView depthView,
  VkClearValue* clearColor,
  VkClearValue* clearDepth
);

void core_endDynamicRendering(Core* self, VkCommandBuffer cmdBuf);
void core_recreateSwapchain(Core* self);

void core_destroy(Core* self);

void _core_setObjectName(Core* self, VkObjectType objType, u64 objHandle, const char* name);

#define CORE_SET_OBJECT_NAME(core, type, handle, name)                         \
  _core_setObjectName((core), (type), (u64)(uintptr_t)(handle), (name))

#define CORE_SET_OBJECT_NAME_FMT(core, type, handle, fmt, ...)                 \
  do {                                                                         \
    char objName[256];                                                         \
    snprintf(objName, sizeof(objName), fmt, __VA_ARGS__);                      \
    CORE_SET_OBJECT_NAME(core, type, handle, objName);                         \
  } while (0)

#endif

