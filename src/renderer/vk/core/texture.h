#ifndef TEXTURE_H
#define TEXTURE_H

#include "base_image.h"

typedef struct Core Core;

typedef struct Texture {
  BaseImage baseImage;
  Core* core;
  VkDeviceMemory mem;
  VkSampler sampler;
} Texture;

typedef struct TextureDescriptor {
  Texture* tex;
  VkImageType imgType;
  VkExtent3D imgExtent;
  VkFormat format;
  VkFilter magFilter;
  VkFilter minFilter;
  VkImageAspectFlags aspectFlags;
  VkSamplerAddressMode addressMode;
  const void* pixels;
  bool isCubemap;
  bool genMipmaps;
} TextureDescriptor;

Texture texture_create(Core* core);
Texture texture_createNamed(Core* core, const char* name);

void texture2D_loadFromMemory(Texture* self, const void* data, size_t dataSize, VkFormat format);
void texture2D_loadFromFile(Texture* self, const char* path, bool isSRGB);
void textureCubemap_loadFromFile(Texture* self, const char* path);

void texture_imageMemoryBarrier(
  Texture* self,
  VkCommandBuffer cmd,
  VkImageLayout newLayout,
  VkPipelineStageFlags srcStageMask,
  VkPipelineStageFlags dstStageMask
);

void texture_destroy(Texture* self);

#endif

