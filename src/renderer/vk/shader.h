#ifndef SHADER_H
#define SHADER_H

#include <vulkan/vulkan_core.h>

// Using boolean result to skip failed creation.
// E.g. to not terminate app if using live update shaders.

bool createShaderModuleFromBinary(VkShaderModule* dst, VkDevice device, const char* path);
bool createShaderModuleFromText(VkShaderModule* dst, VkDevice device, const char* path);

#endif

