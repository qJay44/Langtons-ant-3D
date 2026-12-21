#include "pipeline_text.h"

#include "../core/core.h"
#include "../shader.h"
#include "../utils_vk.h"
#include "renderer/vk/vertex_vk.h"

static void PipelineText_createDescriptorSetLayouts(PipelineText* self, Core* core) {
  VkDescriptorSetLayoutBinding layoutBindingsSet0[1] = {
    (VkDescriptorSetLayoutBinding){
      .binding = 0,
      .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
      .descriptorCount = 1,
      .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
    },
  };

  self->descSetLayouts[0] = core_createDescriptorSetLayout(core, layoutBindingsSet0, 1);
  LOG_DEBUG_VERBOSE("Created Text Pipeline set layouts");
}

static void PipelineText_allocateDescriptorSets(
  PipelineText* self,
  VkDescriptorSet* descSets,
  u32 numDescSets,
  u32 descSetLayoutIdx
) {
  VkDescriptorSetLayout* layouts = malloc(numDescSets * sizeof(VkDescriptorSetLayout));

  for (u32 i = 0; i < numDescSets; i++)
    layouts[i] = self->descSetLayouts[descSetLayoutIdx];

  VkDescriptorSetAllocateInfo allocInfo = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
    .descriptorPool = self->descPool,
    .descriptorSetCount = numDescSets,
    .pSetLayouts = layouts,
  };

  VkResult res = vkAllocateDescriptorSets(self->device, &allocInfo, descSets);
  CHECK_VK_RESULT(res, "vkAllocateDescriptorSets");

  free(layouts);
  LOG_DEBUG_VERBOSE("Allocated Text Pipeline descriptor sets");
}

static void PipelineText_createPipeline(PipelineText* self, const PipelineDescriptor* desc, const PipelineTextPushConstants* push) {
  VkSpecializationMapEntry specMapEntry = {
    .constantID = 0,
    .offset = 0,
    .size = sizeof(PipelineTextPushConstants),
  };

  VkSpecializationInfo specInfo = {
    .mapEntryCount = 1,
    .pMapEntries = &specMapEntry,
    .dataSize = sizeof(PipelineTextPushConstants),
    .pData = push,
  };

  VkPipelineShaderStageCreateInfo shaderStageInfos[2] = {
    (VkPipelineShaderStageCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
      .stage = VK_SHADER_STAGE_VERTEX_BIT,
      .module = self->vs,
      .pName = "main",
      .pSpecializationInfo = &specInfo,
    },
    (VkPipelineShaderStageCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
      .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
      .module = self->fs,
      .pName = "main",
      .pSpecializationInfo = &specInfo,
    },
  };

  VkPipelineVertexInputStateCreateInfo vertexInputStateInfo = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
    .vertexBindingDescriptionCount = sizeof(PT_BINDING_DESCRIPTIONS) / sizeof(PT_BINDING_DESCRIPTIONS[0]),
    .vertexAttributeDescriptionCount = sizeof(PT_ATTRIBUTE_DESCRIPTIONS) / sizeof(PT_ATTRIBUTE_DESCRIPTIONS[0]),
    .pVertexBindingDescriptions = PT_BINDING_DESCRIPTIONS,
    .pVertexAttributeDescriptions = PT_ATTRIBUTE_DESCRIPTIONS,
  };

  VkPipelineInputAssemblyStateCreateInfo inputAssemblyStateInfo = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
    .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
    .primitiveRestartEnable = VK_FALSE,
  };

  VkViewport viewport = {
    .x = 0.f,
    .y = (float)(desc->windowExtent.height),
    .width = (float)(desc->windowExtent.width),
    .height = -(float)(desc->windowExtent.height),
    .minDepth = 0.f,
    .maxDepth = 1.f,
  };

  VkRect2D scissor = {
    .offset = {0},
    .extent = desc->windowExtent,
  };

  VkPipelineViewportStateCreateInfo viewportStateInfo = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
    .viewportCount = 1,
    .pViewports = &viewport,
    .scissorCount = 1,
    .pScissors = &scissor,
  };

  VkPipelineRasterizationStateCreateInfo rasterStateInfo = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
    .polygonMode = VK_POLYGON_MODE_FILL,
    .cullMode = VK_CULL_MODE_NONE,
    .frontFace = VK_FRONT_FACE_CLOCKWISE,
    .lineWidth = 1.f,
  };

  VkPipelineMultisampleStateCreateInfo multisampleStateInfo = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
    .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
    .sampleShadingEnable = VK_FALSE,
    .minSampleShading = 1.f,
  };

  VkPipelineDepthStencilStateCreateInfo depthStencilStateInfo = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
    .depthTestEnable = VK_FALSE,
    .depthWriteEnable = VK_TRUE,
    .depthCompareOp = VK_COMPARE_OP_LESS,
    .depthBoundsTestEnable = VK_FALSE,
    .stencilTestEnable = VK_FALSE,
    .front = {0},
    .back = {0},
    .minDepthBounds = 0.f,
    .maxDepthBounds = 1.f,
  };

  VkPipelineColorBlendAttachmentState blendAttachState = {
    .blendEnable = VK_TRUE,
    .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
    .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
    .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
    .colorBlendOp = VK_BLEND_OP_ADD,
    .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
    .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
    .alphaBlendOp = VK_BLEND_OP_ADD,
  };

  VkPipelineColorBlendStateCreateInfo blendStateInfo = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
    .logicOpEnable = VK_FALSE,
    .logicOp = VK_LOGIC_OP_COPY,
    .attachmentCount = 1,
    .pAttachments = &blendAttachState,
  };

  VkPushConstantRange pushConstantRange = {
    .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
    .offset = 0,
    .size = sizeof(PipelineTextPushConstants),
  };

  VkPipelineLayoutCreateInfo layoutInfo = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
    .setLayoutCount = 1,
    .pSetLayouts = self->descSetLayouts,
    .pushConstantRangeCount = 1,
    .pPushConstantRanges = &pushConstantRange,
  };

  VkResult res = vkCreatePipelineLayout(self->device, &layoutInfo, NULL, &self->pipelineLayout);
  CHECK_VK_RESULT(res, "vkCreatePipelineLayout");

  VkPipelineRenderingCreateInfo renderingInfo = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR,
    .viewMask = 0,
    .colorAttachmentCount = 1,
    .pColorAttachmentFormats = &desc->colorFormat,
    .depthAttachmentFormat = desc->depthFormat,
    .stencilAttachmentFormat = VK_FORMAT_UNDEFINED,
  };

  VkGraphicsPipelineCreateInfo pipelineInfo = {
    .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
    .pNext = &renderingInfo,
    .stageCount = 2,
    .pStages = shaderStageInfos,
    .pVertexInputState   = &vertexInputStateInfo,
    .pInputAssemblyState = &inputAssemblyStateInfo,
    .pViewportState      = &viewportStateInfo,
    .pRasterizationState = &rasterStateInfo,
    .pMultisampleState   = &multisampleStateInfo,
    .pDepthStencilState  = &depthStencilStateInfo,
    .pColorBlendState    = &blendStateInfo,
    .layout = self->pipelineLayout,
    .subpass = 0,
    .basePipelineHandle = VK_NULL_HANDLE,
    .basePipelineIndex = -1,
  };

  res = vkCreateGraphicsPipelines(self->device, VK_NULL_HANDLE, 1, &pipelineInfo, NULL, &self->pipeline);
  CHECK_VK_RESULT(res, "vkCreateGraphicsPipelines");
  LOG_DEBUG("Created graphics pipeline");
}

void pipelineText_updateDescriptorSets_Textures(PipelineText* self, Texture* texFontAtlas) {
  VkDescriptorImageInfo imageInfos[1] = {
    (VkDescriptorImageInfo){
      .sampler = texFontAtlas->sampler,
      .imageView = texFontAtlas->baseImage.imageView,
      .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    },
  };

  const u32 writeDescriptorSetsCount = 1;
  VkWriteDescriptorSet* writeDescriptorSets = malloc(writeDescriptorSetsCount * sizeof(VkWriteDescriptorSet));

  for (u32 i = 0, wdsIdx = 0; i < 1; i++) {
    writeDescriptorSets[wdsIdx++] = (VkWriteDescriptorSet){
      .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
      .dstSet = self->descSetTexture,
      .dstBinding = 0,
      .dstArrayElement = 0,
      .descriptorCount = 1,
      .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
      .pImageInfo = &imageInfos[0],
    };
  }

  vkUpdateDescriptorSets(self->device, writeDescriptorSetsCount, writeDescriptorSets, 0, NULL);

  free(writeDescriptorSets);
}

PipelineText pipelineText_create(const PipelineDescriptor* desc, const PipelineTextPushConstants* push) {
  PipelineText self = {0};
  self.numImages = desc->core->numSwapchainImages;
  self.device = desc->core->device;
  self.descPool = desc->descPool;
  createShaderModuleFromText(&self.vs, desc->core->device, "src/renderer/vk/shaders/text.vert");
  createShaderModuleFromText(&self.fs, desc->core->device, "src/renderer/vk/shaders/text.frag");

  PipelineText_createDescriptorSetLayouts(&self, desc->core);
  PipelineText_allocateDescriptorSets(&self, &self.descSetTexture, 1, 0);
  PipelineText_createPipeline(&self, desc, push);

  return self;
}

void pipelineText_bind(PipelineText* self, VkCommandBuffer cmdBuf, const PipelineTextPushConstants* push) {
  vkCmdBindPipeline(cmdBuf, VK_PIPELINE_BIND_POINT_GRAPHICS, self->pipeline);
  vkCmdBindDescriptorSets(cmdBuf, VK_PIPELINE_BIND_POINT_GRAPHICS, self->pipelineLayout, 0, 1, &self->descSetTexture, 0, NULL);
  vkCmdPushConstants(cmdBuf, self->pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PipelineTextPushConstants), push);
}

void pipelineText_updateDescriptorSets(
  PipelineText* self,
  Texture* texFontAtlas
) {
  pipelineText_updateDescriptorSets_Textures(self, texFontAtlas);
}

void pipelineText_destroy(PipelineText* self) {
  vkDestroyDescriptorSetLayout(self->device, self->descSetLayouts[0], NULL);
  vkDestroyPipelineLayout(self->device, self->pipelineLayout, NULL);
  vkDestroyPipeline(self->device, self->pipeline, NULL);
  vkDestroyShaderModule(self->device, self->vs, NULL);
  vkDestroyShaderModule(self->device, self->fs, NULL);

  LOG_DEBUG_VERBOSE("Destroyed Text pipeline");
}

