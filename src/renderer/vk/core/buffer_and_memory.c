#include "buffer_and_memory.h"

#include "../utils_vk.h"

BufferAndMemory bufferAndMemory_create(
  VkDevice device,
  const VkPhysicalDeviceMemoryProperties* physDeviceMemProps,
  VkDeviceSize size,
  VkBufferUsageFlags usage,
  VkMemoryPropertyFlags properties
) {
  BufferAndMemory self;

  VkBufferCreateInfo bufCreateInfo = {
    .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
    .size = size,
    .usage = usage,
    .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
  };

  VkResult res = vkCreateBuffer(device, &bufCreateInfo, NULL, &self.buffer);
  CHECK_VK_RESULT(res, "vkCreateBuffer");

  VkMemoryRequirements memReqs = {0};
  vkGetBufferMemoryRequirements(device, self.buffer, &memReqs);
  self.allocationSize = memReqs.size;

  u32 memTypeIndex = utilsVk_GetMemoryTypeIndex(physDeviceMemProps, memReqs.memoryTypeBits, properties);

  VkMemoryAllocateInfo memAllocInfo = {
    .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
    .allocationSize = memReqs.size,
    .memoryTypeIndex = memTypeIndex,
  };

  res = vkAllocateMemory(device, &memAllocInfo, NULL, &self.mem);
  CHECK_VK_RESULT(res, "vkAllocateMemory");

  res = vkBindBufferMemory(device, self.buffer, self.mem, 0);
  CHECK_VK_RESULT(res, "vkBindBufferMemory");

  return self;
}

void bufferAndMemory_update(BufferAndMemory* self, VkDevice device, const void* data, size_t size) {
  void* mem = NULL;

  VkResult res = vkMapMemory(device, self->mem, 0, size, 0, &mem);
  CHECK_VK_RESULT(res, "vkMapMemory");

  memcpy(mem, data, size);
  vkUnmapMemory(device, self->mem);
}

void bufferAndMemory_destroy(BufferAndMemory* self, VkDevice device) {
  if (self->mem) vkFreeMemory(device, self->mem, NULL);
  if (self->buffer) vkDestroyBuffer(device, self->buffer, NULL);
}

