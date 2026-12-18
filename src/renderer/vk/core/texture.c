#include "texture.h"

#include "core.h"
#include "renderer/vk/utils_vk.h"
#include "renderer/vk/wrappers_vk.h"
#include "stb/stb_image.h"

Texture texture_create(Core* core) {
  Texture self = {
    .core = core,
  };

  return self;
}

Texture texture_createNamed(Core* core, const char* name) {
  Texture self = {
    .baseImage.dbgName = name,
    .core = core,
  };

  return self;
}

void texture2D_loadFromMemory(Texture* self, const void* data, size_t dataSize, bool isSRGB) {
  assert(self->core);

  int imgWidth, imgHeight, imgChannels;
  void* pixels = stbi_load_from_memory((const stbi_uc*)data, dataSize, &imgWidth, &imgHeight, &imgChannels, 0);

  TextureDescriptor desc = {
    .tex = self,
    .imgType = VK_IMAGE_TYPE_2D,
    .format = isSRGB ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM,
    .imgExtent = {
      .width  = (u32)(imgWidth),
      .height = (u32)(imgHeight),
      .depth  = 1
    },
    .pixels = pixels,
  };

  core_createTextureFromData(self->core, &desc);
}

void texture2D_loadFromFile(Texture* self, const char* path, bool isSRGB) {
  assert(self->core);

  TextureDescriptor desc = {
    .tex = self,
    .imgType = VK_IMAGE_TYPE_2D,
    .format = isSRGB ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM,
  };

  core_createTextureFromFile(self->core, path, &desc);
}

void textureCubemap_loadFromFile(Texture* self, const char* path) {
  assert(self->core);

  int imgWidth, imgHeight, imgChannels;
  void* pixels = stbi_load(path, &imgWidth, &imgHeight, &imgChannels, STBI_rgb_alpha);
  if (!pixels)
    LOG_ERRORf("Can't load [%s]", path);

  u32 faceSize = imgWidth / 4;
  TextureDescriptor desc = {
    .tex = self,
    .imgType = VK_IMAGE_TYPE_2D,
    .imgExtent = {
      .width  = faceSize,
      .height = faceSize,
      .depth  = 1
    },
    .format = VK_FORMAT_R8G8B8A8_SRGB,
    .magFilter = VK_FILTER_LINEAR,
    .minFilter = VK_FILTER_LINEAR,
    .aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT,
    .addressMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
    .pixels = pixels,
    .isCubemap = true,
  };

  VkImageUsageFlags imageUsage =
    VK_IMAGE_USAGE_SAMPLED_BIT |
    VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
    VK_IMAGE_USAGE_TRANSFER_DST_BIT;

  core_createTextureEmpty(self->core, imageUsage, &desc);

  VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
  VkMemoryPropertyFlags properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

  u32 bytesPerPixel = utilsVk_GetBytesPerTexFormat(VK_FORMAT_R8G8B8A8_SRGB);
  size_t imageSize = imgWidth * imgHeight * bytesPerPixel;
  const PhysicalDevice* physDevice = physicalDevices_selected(&self->core->physDevices);
  BufferAndMemory stagingBuf = bufferAndMemory_create(self->core->device, &physDevice->memProps, imageSize, usage, properties);
  bufferAndMemory_update(&stagingBuf, self->core->device, pixels, imageSize);

  wrappersVk_beginCommandBuffer(self->core->copyCmdBuf, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

  wrappersVk_imageMemBarrier2(
    self->core->copyCmdBuf,
    self->baseImage.image,
    self->baseImage.format,
    6,
    1,
    0,
    VK_IMAGE_LAYOUT_UNDEFINED,
    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
  );

  VkBufferImageCopy regions[6] = {0};
  for (u32 i = 0; i < 6; i++) {
    static const u32 skipCols[] = {2, 0, 1, 1, 1, 3};
    static const u32 skipRows[] = {1, 1, 0, 2, 1, 1};

    u32 startX = faceSize * skipCols[i];
    u32 startY = faceSize * skipRows[i];

    regions[i].bufferOffset = (VkDeviceSize)(startY * imgWidth + startX) * bytesPerPixel;
    regions[i].bufferRowLength = imgWidth;
    regions[i].bufferImageHeight = 0;
    regions[i].imageSubresource = (VkImageSubresourceLayers){
      .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
      .mipLevel = 0,
      .baseArrayLayer = i,
      .layerCount = 1,
    };
    regions[i].imageOffset = (VkOffset3D){0, 0, 0};
    regions[i].imageExtent = (VkExtent3D){faceSize, faceSize, 1};
  }

  vkCmdCopyBufferToImage(
    self->core->copyCmdBuf,
    stagingBuf.buffer,
    self->baseImage.image,
    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
    6,
    regions
  );

  wrappersVk_endCommandBufferErrMsg(self->core->copyCmdBuf, "Failed to record copy buffer to image command");

  queue_submitSync(&self->core->queue, self->core->copyCmdBuf);
  queue_waitIdle(&self->core->queue);

  wrappersVk_beginCommandBuffer(self->core->copyCmdBuf, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

  wrappersVk_imageMemBarrier2(
    self->core->copyCmdBuf,
    self->baseImage.image,
    self->baseImage.format,
    6,
    1,
    0,
    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
  );

  wrappersVk_endCommandBufferErrMsg(self->core->copyCmdBuf, "Failed to record image transition command");

  queue_submitSync(&self->core->queue, self->core->copyCmdBuf);
  queue_waitIdle(&self->core->queue);

  bufferAndMemory_destroy(&stagingBuf, self->core->device);

  LOG_DEBUGf("Loaded cubemap from [%s]", path);
}

void texture_imageMemoryBarrier(
  Texture* self,
  VkCommandBuffer cmd,
  VkImageLayout newLayout,
  VkPipelineStageFlags srcStageMask,
  VkPipelineStageFlags dstStageMask
) {
	VkAccessFlags srcAccessMask = 0;
	VkAccessFlags dstAccessMask = 0;

	// ------------------------------------------------------------
	// 1. Derive srcAccessMask from srcStageMask
	// ------------------------------------------------------------

	// Any shader stage may read or write storage images
	if (srcStageMask & (VK_PIPELINE_STAGE_VERTEX_SHADER_BIT |
		VK_PIPELINE_STAGE_TESSELLATION_CONTROL_SHADER_BIT |
		VK_PIPELINE_STAGE_TESSELLATION_EVALUATION_SHADER_BIT |
		VK_PIPELINE_STAGE_GEOMETRY_SHADER_BIT |
		VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT |
		VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT |
		VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR))
	{
		srcAccessMask |= VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
	}

	if (srcStageMask & VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT)
		srcAccessMask |= VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

	if (srcStageMask & VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT)
		srcAccessMask |= VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
		VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

	if (srcStageMask & VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT)
		srcAccessMask |= VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

	if (srcStageMask & VK_PIPELINE_STAGE_TRANSFER_BIT)
		srcAccessMask |= VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT;

	// ------------------------------------------------------------
	// 2. Derive dstAccessMask from dstStageMask
	// ------------------------------------------------------------

	if (dstStageMask & (VK_PIPELINE_STAGE_VERTEX_SHADER_BIT |
		VK_PIPELINE_STAGE_TESSELLATION_CONTROL_SHADER_BIT |
		VK_PIPELINE_STAGE_TESSELLATION_EVALUATION_SHADER_BIT |
		VK_PIPELINE_STAGE_GEOMETRY_SHADER_BIT |
		VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT |
		VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT |
		VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR))
	{
		dstAccessMask |= VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
	}

	if (dstStageMask & VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT)
		dstAccessMask |= VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

	if (dstStageMask & VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT)
		dstAccessMask |= VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
		VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

	if (dstStageMask & VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT)
		dstAccessMask |= VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

	if (dstStageMask & VK_PIPELINE_STAGE_TRANSFER_BIT)
		dstAccessMask |= VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT;

	// ------------------------------------------------------------
	// 3. Build the barrier
	// ------------------------------------------------------------

	VkImageSubresourceRange Range = {
		.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
		.baseMipLevel = 0,
		.levelCount = VK_REMAINING_MIP_LEVELS,
		.baseArrayLayer = 0,
		.layerCount = VK_REMAINING_ARRAY_LAYERS
	};

	VkImageMemoryBarrier barrier = {
    .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
    .oldLayout = self->baseImage.layout,
    .newLayout = newLayout,
    .srcAccessMask = srcAccessMask,
    .dstAccessMask = dstAccessMask,
    .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
    .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
    .image = self->baseImage.image,
    .subresourceRange = Range,
  };

	// ------------------------------------------------------------
	// 4. Issue the barrier
	// ------------------------------------------------------------

	vkCmdPipelineBarrier(
		cmd,
		srcStageMask,
		dstStageMask,
		0,
		0, NULL,
		0, NULL,
		1, &barrier
	);

	self->baseImage.layout = newLayout;
}

void texture_destroy(Texture* self) {
  VkDevice device = self->core->device;
  baseImage_destroy(&self->baseImage, device);

  if (self->sampler != VK_NULL_HANDLE) vkDestroySampler(device, self->sampler, NULL);
  if (self->mem     != VK_NULL_HANDLE) vkFreeMemory(device, self->mem, NULL);

  self->sampler = VK_NULL_HANDLE;
  self->mem     = VK_NULL_HANDLE;
}

