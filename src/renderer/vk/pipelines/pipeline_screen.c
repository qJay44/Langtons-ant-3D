#include "pipeline_screen.h"

#include "../core/core.h"
#include "../shader.h"
#include "../utils_vk.h"

enum BindingSet0 {
  BindingSet0_ubo,
  BindingSet0_BindingSet0Num
};

enum BindingSet1 {
  BindingSet1_textureGrid,
  BindingSet1_textureSkybox,
  BindingSet1_BindingSet1Num
};

static void PipelineScreen_createDescriptorSetLayouts(PipelineScreen* self, Core* core) {
  VkDescriptorSetLayoutBinding layoutBindingsSet0[1] = {
    (VkDescriptorSetLayoutBinding){
      .binding = BindingSet0_ubo,
      .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
      .descriptorCount = 1,
      .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
    },
  };

  VkDescriptorSetLayoutBinding layoutBindingsSet1[2] = {
    (VkDescriptorSetLayoutBinding){
      .binding = BindingSet1_textureGrid,
      .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
      .descriptorCount = 1,
      .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
    },
    (VkDescriptorSetLayoutBinding){
      .binding = BindingSet1_textureSkybox,
      .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
      .descriptorCount = 1,
      .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
    }
  };

  self->descSetLayouts[0] = core_createDescriptorSetLayout(core, layoutBindingsSet0, 1);
  self->descSetLayouts[1] = core_createDescriptorSetLayout(core, layoutBindingsSet1, 2);
  LOG_DEBUG_VERBOSE("Created Screen Pipeline set layouts");
}

static void PipelineScreen_allocateDescriptorSets(
  PipelineScreen* self,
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
  LOG_DEBUG_VERBOSE("Allocated Screen Pipeline descriptor sets");
}

static void PipelineScreen_createPipeline(PipelineScreen* self, const PipelineDescriptor* desc) {
  VkPipelineShaderStageCreateInfo shaderStageInfos[2] = {
    (VkPipelineShaderStageCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
      .stage = VK_SHADER_STAGE_VERTEX_BIT,
      .module = self->vs,
      .pName = "main",
    },
    (VkPipelineShaderStageCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
      .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
      .module = self->fs,
      .pName = "main",
    },
  };

  VkPipelineVertexInputStateCreateInfo vertexInputStateInfo = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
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
    .blendEnable = VK_FALSE,
    .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
  };

  VkPipelineColorBlendStateCreateInfo blendStateInfo = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
    .logicOpEnable = VK_FALSE,
    .logicOp = VK_LOGIC_OP_COPY,
    .attachmentCount = 1,
    .pAttachments = &blendAttachState,
  };

  VkPipelineLayoutCreateInfo layoutInfo = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
    .setLayoutCount = 2,
    .pSetLayouts = self->descSetLayouts,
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

void pipelineScreen_updateDescriptorSets_UBO(PipelineScreen* self, BufferAndMemory* ubos) {
  VkDescriptorBufferInfo* bufferInfoUBOs = malloc(self->numImages * sizeof(VkDescriptorBufferInfo));

  for (u32 i = 0; i < self->numImages; i++) {
    bufferInfoUBOs[i].buffer = ubos[i].buffer;
    bufferInfoUBOs[i].offset = 0;
    bufferInfoUBOs[i].range = VK_WHOLE_SIZE;
  }

  const u32 writeDescriptorSetsCount = self->numImages * BindingSet0_BindingSet0Num;
  VkWriteDescriptorSet* writeDescriptorSets = malloc(writeDescriptorSetsCount * sizeof(VkWriteDescriptorSet));

  for (u32 i = 0, wdsIdx = 0; i < self->numImages; i++) {
    VkDescriptorSet dstSet = self->descSetsUBO[i];

    writeDescriptorSets[wdsIdx++] = (VkWriteDescriptorSet){
      .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
      .dstSet = dstSet,
      .dstBinding = BindingSet0_ubo,
      .dstArrayElement = 0,
      .descriptorCount = 1,
      .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
      .pBufferInfo = &bufferInfoUBOs[i],
    };
  }

  vkUpdateDescriptorSets(self->device, writeDescriptorSetsCount, writeDescriptorSets, 0, NULL);

  free(bufferInfoUBOs);
  free(writeDescriptorSets);
}

void pipelineScreen_updateDescriptorSets_Textures(PipelineScreen* self, Texture* texGrid, Texture* texSkybox) {
  VkDescriptorImageInfo imageInfos[2] = {
    (VkDescriptorImageInfo){
      .sampler = texGrid->sampler,
      .imageView = texGrid->baseImage.imageView,
      .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    },
    (VkDescriptorImageInfo){
      .sampler = texSkybox->sampler,
      .imageView = texSkybox->baseImage.imageView,
      .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    }
  };

  const u32 writeDescriptorSetsCount = 1 * BindingSet1_BindingSet1Num;
  VkWriteDescriptorSet* writeDescriptorSets = malloc(writeDescriptorSetsCount * sizeof(VkWriteDescriptorSet));

  for (u32 i = 0, wdsIdx = 0; i < 1; i++) {
    writeDescriptorSets[wdsIdx++] = (VkWriteDescriptorSet){
      .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
      .dstSet = self->descSetTextures,
      .dstBinding = BindingSet1_textureGrid,
      .dstArrayElement = 0,
      .descriptorCount = 1,
      .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
      .pImageInfo = &imageInfos[0],
    };

    writeDescriptorSets[wdsIdx++] = (VkWriteDescriptorSet){
      .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
      .dstSet = self->descSetTextures,
      .dstBinding = BindingSet1_textureSkybox,
      .dstArrayElement = 0,
      .descriptorCount = 1,
      .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
      .pImageInfo = &imageInfos[1],
    };
  }

  vkUpdateDescriptorSets(self->device, writeDescriptorSetsCount, writeDescriptorSets, 0, NULL);

  free(writeDescriptorSets);
}

PipelineScreen pipelineScreen_create(const PipelineDescriptor* desc) {
  PipelineScreen self = {0};
  self.numImages = desc->core->numSwapchainImages;
  self.device = desc->core->device;
  self.descPool = desc->descPool;
  self.descSetsUBO = malloc(self.numImages * sizeof(self.descSetsUBO[0]));
  createShaderModuleFromText(&self.vs, desc->core->device, "src/renderer/vk/shaders/voxel.vert");
  createShaderModuleFromText(&self.fs, desc->core->device, "src/renderer/vk/shaders/voxel.frag");

  PipelineScreen_createDescriptorSetLayouts(&self, desc->core);
  PipelineScreen_allocateDescriptorSets(&self, self.descSetsUBO, self.numImages, 0);
  PipelineScreen_allocateDescriptorSets(&self, &self.descSetTextures, 1, 1);
  PipelineScreen_createPipeline(&self, desc);

  return self;
}

void pipelineScreen_bind(PipelineScreen* self, VkCommandBuffer cmdBuf, u32 imageIdx) {
  VkDescriptorSet activeDescSets[2] = {self->descSetsUBO[imageIdx], self->descSetTextures};
  vkCmdBindPipeline(cmdBuf, VK_PIPELINE_BIND_POINT_GRAPHICS, self->pipeline);
  vkCmdBindDescriptorSets(cmdBuf, VK_PIPELINE_BIND_POINT_GRAPHICS, self->pipelineLayout, 0, 2, activeDescSets, 0, NULL);
}

void pipelineScreen_updateDescriptorSets(
  PipelineScreen* self,
  BufferAndMemory* ubos,
  Texture* texGrid,
  Texture* texSkybox
) {
  pipelineScreen_updateDescriptorSets_UBO(self, ubos);
  pipelineScreen_updateDescriptorSets_Textures(self, texGrid, texSkybox);
}

void pipelineScreen_destroy(PipelineScreen* self) {
  for (u32 i = 0; i < 2; i++)
    vkDestroyDescriptorSetLayout(self->device, self->descSetLayouts[i], NULL);

  vkDestroyPipelineLayout(self->device, self->pipelineLayout, NULL);
  vkDestroyPipeline(self->device, self->pipeline, NULL);
  vkDestroyShaderModule(self->device, self->vs, NULL);
  vkDestroyShaderModule(self->device, self->fs, NULL);

  free(self->descSetsUBO);
  LOG_DEBUG_VERBOSE("Destroyed Screen pipeline");
}

