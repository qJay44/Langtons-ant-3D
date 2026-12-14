#include "queue.h"

#include "../wrappers_vk.h"
#include "../utils_vk.h"

static void Queue_createSyncObjects(Queue* self) {
  self->renderFinishedSems = malloc(self->numImages * sizeof(self->renderFinishedSems[0]));

  VkFenceCreateInfo fenceInfo = {
    .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
    .flags = VK_FENCE_CREATE_SIGNALED_BIT, // Start signaled to avoid stalls
  };

  for (u32 i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    self->imageAvailableSems[i] = wrappersVk_createSemaphore(self->device);
    VkResult res = vkCreateFence(self->device, &fenceInfo, NULL, &self->inFlightFences[i]);
    CHECK_VK_RESULT(res, "vkCreateFence");
  }

  for (u32 i = 0; i < self->numImages; i++)
    self->renderFinishedSems[i] = wrappersVk_createSemaphore(self->device);
}

Queue queue_create(VkDevice device, VkSwapchainKHR swapchain, u32 queueFamily, u32 queueIndex, u32 numImages) {
  Queue self = {0};

  self.device = device;
  self.swapchain = swapchain;
  self.numImages = numImages;

  vkGetDeviceQueue(device, queueFamily, queueIndex, &self.queue);
  LOG_DEBUG("Queue acquired");

  Queue_createSyncObjects(&self);

  return self;
}

u32 queue_acquireNextImage(Queue* self) {
  vkWaitForFences(self->device, 1, &self->inFlightFences[self->frameIndex], VK_TRUE, UINT64_MAX);

  u32 imageIndex = 0;
  VkResult res = vkAcquireNextImageKHR(
    self->device,
    self->swapchain,
    UINT64_MAX,
    self->imageAvailableSems[self->frameIndex],
    VK_NULL_HANDLE,
    &imageIndex
  );
  CHECK_VK_RESULT(res, "vkAcquireNextImageKHR");

  return imageIndex;
}

void queue_submitSync(Queue* self, VkCommandBuffer cmdBuf) {
  VkSubmitInfo submitInfo = {
    .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
    .waitSemaphoreCount = 0,
    .pWaitSemaphores = VK_NULL_HANDLE,
    .pWaitDstStageMask = VK_NULL_HANDLE,
    .commandBufferCount = 1,
    .pCommandBuffers = &cmdBuf,
    .signalSemaphoreCount = 0,
    .pSignalSemaphores = VK_NULL_HANDLE,
  };

  VkResult res = vkQueueSubmit(self->queue, 1, &submitInfo, NULL);
  CHECK_VK_RESULT(res, "vkQueueSubmit");
}

void queue_submitAsync(Queue* self, VkCommandBuffer* cmdBufs, u32 numCmdBufs, u32 imageIndex) {
  VkPipelineStageFlags waitFlags = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

  VkSubmitInfo submitInfo = {
    .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
    .waitSemaphoreCount = 1,
    .pWaitSemaphores = &self->imageAvailableSems[self->frameIndex],
    .pWaitDstStageMask = &waitFlags,
    .commandBufferCount = numCmdBufs,
    .pCommandBuffers = cmdBufs,
    .signalSemaphoreCount = 1,
    .pSignalSemaphores = &self->renderFinishedSems[imageIndex],
  };

  vkResetFences(self->device, 1, &self->inFlightFences[self->frameIndex]);
  VkResult res = vkQueueSubmit(self->queue, 1, &submitInfo, self->inFlightFences[self->frameIndex]);
  CHECK_VK_RESULT(res, "vkQueueSubmit");
}

void queue_submitAsyncSingle(Queue* self, VkCommandBuffer cmdBuf, u32 imageIndex) {
  queue_submitAsync(self, &cmdBuf, 1, imageIndex);
}

void queue_present(Queue* self, u32 imageIndex) {
  VkPresentInfoKHR presentInfo = {
    .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
    .waitSemaphoreCount = 1,
    .pWaitSemaphores = &self->renderFinishedSems[imageIndex],
    .swapchainCount = 1,
    .pSwapchains = &self->swapchain,
    .pImageIndices = &imageIndex,
  };

  VkResult res = vkQueuePresentKHR(self->queue, &presentInfo);
  CHECK_VK_RESULT(res, "vkQueuePresentKHR");

  self->frameIndex = (self->frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
}

void queue_waitIdle(Queue* self) {
  vkQueueWaitIdle(self->queue);
}

void queue_destroy(Queue* self) {
  for (u32 i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    vkDestroySemaphore(self->device, self->imageAvailableSems[i], NULL);
    vkDestroyFence(self->device, self->inFlightFences[i], NULL);
  }

  for (u32 i = 0; i < self->numImages; i++)
    vkDestroySemaphore(self->device, self->renderFinishedSems[i], NULL);

  free(self->renderFinishedSems);
}

