#ifndef QUEUE_H
#define QUEUE_H

#include <vulkan/vulkan_core.h>

#define MAX_FRAMES_IN_FLIGHT 2

typedef struct Queue {
  VkDevice device;
  VkSwapchainKHR swapchain;
  VkQueue queue;
  VkSemaphore imageAvailableSems[MAX_FRAMES_IN_FLIGHT];
  VkFence inFlightFences[MAX_FRAMES_IN_FLIGHT];
  u32 frameIndex;

  u32 numImages;
  VkSemaphore* renderFinishedSems;
} Queue;

Queue queue_create(VkDevice device, VkSwapchainKHR swapchain, u32 queueFamily, u32 queueIndex, u32 numImages);
u32 queue_acquireNextImage(Queue* self);

void queue_submitSync(Queue* self, VkCommandBuffer cmdBuf);
void queue_submitAsync(Queue* self, VkCommandBuffer* cmdBufs, u32 numCmdBufs, u32 imageIndex);
void queue_submitAsyncSingle(Queue* self, VkCommandBuffer cmdBus, u32 imageIndex);
void queue_present(Queue* self, u32 imageIndex);
void queue_waitIdle(Queue* self);
void queue_destroy(Queue* self);

#endif

