#ifndef BUFFER_AND_MEMORY_H
#define BUFFER_AND_MEMORY_H

#include <vulkan/vulkan_core.h>

typedef struct BufferAndMemory {
  VkBuffer buffer;
  VkDeviceMemory mem;
  VkDeviceSize allocationSize;
} BufferAndMemory;

BufferAndMemory bufferAndMemory_create(
  VkDevice device,
  const VkPhysicalDeviceMemoryProperties* physDeviceMemProps,
  VkDeviceSize size,
  VkBufferUsageFlags usage,
  VkMemoryPropertyFlags properties
);

void bufferAndMemory_update(BufferAndMemory* self, VkDevice device, const void* data, size_t size);
void bufferAndMemory_destroy(BufferAndMemory* self, VkDevice device);

#endif

