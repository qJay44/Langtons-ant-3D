#include "texture.h"

#include "core.h"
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

  VkFormat format = isSRGB ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;
  VkExtent3D imageExtent = {
    .width  = (u32)(imgWidth),
    .height = (u32)(imgHeight),
    .depth  = 1
  };

  core_createTextureFromData_2D(self->core, pixels, format, imageExtent, self, false);
}

void texture2D_loadFromFile(Texture* self, const char* path, bool isSRGB) {
  assert(self->core);
  VkFormat format = isSRGB ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;
  core_createTextureFromFile_2D(self->core, path, self, format);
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

