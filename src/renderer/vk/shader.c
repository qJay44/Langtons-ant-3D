#include "shader.h"

#include "renderer/vk/utils_vk.h"

#include <glslang/Include/glslang_c_shader_types.h>
#include <glslang/Public/resource_limits_c.h>

#define LOG_GLSLANG_ERROR(msg) \
  _LOG_PRINT(_LOG_CLR_RED, "GLSLANG", msg)

static glslang_stage_t GetStageFromPath(const char* path) {
  size_t pathLen = strlen(path);

  if (pathLen < 6)
    LOG_ERRORf("Unexpected file [%s]", path);

  const char* extention = strrchr(path, '.');

  if (!extention)
    LOG_ERRORf("Unexpected file extention in [%s]", path);

  if (strcmp(extention, ".vert") == 0) return GLSLANG_STAGE_VERTEX;
  if (strcmp(extention, ".frag") == 0) return GLSLANG_STAGE_FRAGMENT;

  LOG_ERRORf("Unexpected file extension in [%s]", path);
}

static u32* compile(VkDevice device, glslang_stage_t stage, const char* shaderStr, VkShaderModule* shaderModule, size_t* outSpirvDataLen) {
  glslang_input_t input = {0};
  input.language = GLSLANG_SOURCE_GLSL;
  input.stage = stage;
  input.client = GLSLANG_CLIENT_VULKAN;
  input.client_version = GLSLANG_TARGET_VULKAN_1_1;
  input.target_language = GLSLANG_TARGET_SPV;
  input.target_language_version = GLSLANG_TARGET_SPV_1_3;
  input.code = shaderStr;
  input.default_version = 100;
  input.default_profile = GLSLANG_NO_PROFILE;
  input.force_default_version_and_profile = false;
  input.forward_compatible = false;
  input.messages = GLSLANG_MSG_DEFAULT_BIT;
  input.resource = glslang_default_resource();

  glslang_shader_t* shader = glslang_shader_create(&input);

	if (!glslang_shader_preprocess(shader, &input))	{
    LOG_GLSLANG_ERROR("GLSL preprocessing failed");
    LOG_GLSLANG_ERROR(glslang_shader_get_info_log(shader));
    LOG_GLSLANG_ERROR(glslang_shader_get_info_debug_log(shader));
    glslang_shader_delete(shader);
		return NULL;
	}

	if (!glslang_shader_parse(shader, &input)) {
    LOG_GLSLANG_ERROR("GLSL parsing failed");
    LOG_GLSLANG_ERROR(glslang_shader_get_info_log(shader));
    LOG_GLSLANG_ERROR(glslang_shader_get_info_debug_log(shader));
    glslang_shader_delete(shader);
		return NULL;
	}

	glslang_program_t* program = glslang_program_create();
	glslang_program_add_shader(program, shader);

	if (!glslang_program_link(program, GLSLANG_MSG_SPV_RULES_BIT | GLSLANG_MSG_VULKAN_RULES_BIT)) {
    LOG_GLSLANG_ERROR("GLSL linking failed");
    LOG_GLSLANG_ERROR(glslang_shader_get_info_log(shader));
    LOG_GLSLANG_ERROR(glslang_shader_get_info_debug_log(shader));
    glslang_shader_delete(shader);
		return NULL;
	}

  glslang_program_SPIRV_generate(program, stage);
  *outSpirvDataLen = glslang_program_SPIRV_get_size(program);
  u32* spirvData = malloc(*outSpirvDataLen * sizeof(u32));
  glslang_program_SPIRV_get(program, spirvData);

  const char* spirvMsg = glslang_program_SPIRV_get_messages(program);
  if (spirvMsg)
    _LOG_PRINT(_LOG_CLR_RED, "SPIR-V", spirvMsg);

  VkShaderModuleCreateInfo shaderCreateInfo = {
    .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
    .codeSize = *outSpirvDataLen * sizeof(u32),
    .pCode = spirvData,
  };

  VkResult res = vkCreateShaderModule(device, &shaderCreateInfo, NULL, shaderModule);
  CHECK_VK_RESULT(res, "vkCreateShaderModule");

  glslang_program_delete(program);
  glslang_shader_delete(shader);

  return spirvData;
}

bool createShaderModuleFromBinary(VkShaderModule* dst, VkDevice device, const char* path) {
  char* shaderStr = readFile(path);

  VkShaderModuleCreateInfo shaderCreateInfo = {
    .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
    .flags = 0,
    .codeSize = strlen(shaderStr) * sizeof(shaderStr[0]),
    .pCode = (const u32*)shaderStr,
  };

  VkResult res = vkCreateShaderModule(device, &shaderCreateInfo, NULL, dst);
  CHECK_VK_RESULT(res, "vkCreateShaderModule");
  LOG_DEBUGf("Created shader from binary file: [%s]", path);

  free(shaderStr);

  return true;
}

bool createShaderModuleFromText(VkShaderModule* dst, VkDevice device, const char* path) {
  char* shaderStr = readFile(path);

  glslang_stage_t stage = GetStageFromPath(path);

  glslang_initialize_process();

  size_t spirvDataLen = 0;
  u32* spirvData = compile(device, stage, shaderStr, dst, &spirvDataLen);
  if (spirvDataLen) {
    LOG_DEBUGf("Created .spv shader from text file: [%s]", path);
    char writePath[256];

    int written = snprintf(writePath, sizeof(writePath), "Build/spv/%s.spv",  getFileName(path));
    if (written < 0)
      LOG_ERRORf("Error creating SPIR-V binary path from [%s]", path);
    else if ((size_t)written >= sizeof(writePath))
      LOG_WARNINGf("Truncated the SPIR-V binary path: [%s]", writePath);

    writeFile(writePath, spirvData, sizeof(u32), spirvDataLen);
    free(spirvData);
  } else {
    LOG_WARNINGf("Compiled data size is 0 from [%s]", path);
  }

  glslang_finalize_process();

  free(shaderStr);

  return spirvDataLen;
}

