#ifndef CORE_H
#define CORE_H

#include "physical_devices.h"
#include "base_image.h"
#include "queue.h"

typedef struct GLFWwindow GLFWwindow;
typedef struct Texture Texture;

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
VkCommandBuffer* core_allocateCommandBuffers(Core* self, u32 count);
VkCommandBuffer core_allocateCommandBuffer(Core* self);
void core_freeCommandBuffers(Core* self, VkCommandBuffer* cmdBufs, u32 count);
void core_freeCommandBuffer(Core* self, VkCommandBuffer cmdBuf);

void core_createTextureFromData_2D(
  Core* self,
  const void* pixels,
  VkFormat format,
  VkExtent3D imageExtent,
  Texture* tex,
  bool isCubemap
);

void core_createTextureFromFile_2D(Core* self, const char* path, Texture* tex, VkFormat format);
void core_createTextureEmpty_2D(Core* self, Texture* tex, VkExtent2D size, VkImageUsageFlags usage, VkFormat format);
void core_destroy(Core* self);

void _core_setObjectName(
    Core* self, VkObjectType objType, u64 objHandle, const char* name);

#define CORE_SET_OBJECT_NAME(core, type, handle, name)                         \
  _core_setObjectName((core), (type), (u64)(uintptr_t)(handle), (name))

#define CORE_SET_OBJECT_NAME_FMT(core, type, handle, fmt, ...)                 \
  do {                                                                         \
    char objName[256];                                                         \
    snprintf(objName, sizeof(objName), fmt, __VA_ARGS__);                      \
    CORE_SET_OBJECT_NAME(core, type, handle, objName);                         \
  } while (0)

#endif

