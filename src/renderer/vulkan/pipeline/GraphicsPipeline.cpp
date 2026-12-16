#include "GraphicsPipeline.hpp"
#include "core/logger.hpp"
#include "resource/types.hpp"

void GraphicsPipeline::create(GraphicsPipelineDescription description) {
    createDescriptorSetLayouts(description);
    createPipelineLayout(description);
    createPipeline(description);

    logger.info("GraphicsPipeline '%s' created", description.typeToString().c_str());
}
void GraphicsPipeline::addDescriptorBuffer(const std::string &name, int set, int binding, VkDescriptorType descriptorType, VkDeviceSize size, int count) {
    if (descriptorBufferMap.count(name)) {
        logger.error("GraphicsPipeline.addDescriptorBuffer: name '%s' already exists", name.c_str());
    }
    auto [pair, ok] = descriptorBufferMap.try_emplace(name, context);

    if (!ok) {
        logger.error("GraphicsPipeline.addDescriptorBuffer: failed to emplace");
    }

    pair->second.create(descriptorSetLayouts[set], binding, descriptorType, size, count);

    descriptorBufferNameToSetIndexMap[name] = set;
}
void* GraphicsPipeline::getDescriptorBuffer(const std::string &name, int index) {
    if (!descriptorBufferMap.count(name)) {
        logger.error("GraphicsPipeline.getDescriptorBuffer: name '%s' does not exists", name.c_str());
    }
    return descriptorBufferMap.at(name).get(index);
}
void GraphicsPipeline::bind(VkCommandBuffer commandBuffer, GraphicsPipeline **currPipeline) {
    if (*currPipeline != this) {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);

        for (auto [key, value] : descriptorBufferMap) {
            vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, descriptorBufferNameToSetIndexMap[key], 1, value.getDescriptorSet(context.currentFrame), 0, NULL);
        }

        *currPipeline = this;
    }
}

VkPipeline GraphicsPipeline::getPipeline() { return pipeline; }
VkPipelineLayout GraphicsPipeline::getPipelineLayout() { return pipelineLayout; }

void GraphicsPipeline::createDescriptorSetLayouts(GraphicsPipelineDescription description) {
    descriptorSetLayouts.resize(description.descriptorSetLayoutBindingMap.size());

    for (auto& [key, value] : description.descriptorSetLayoutBindingMap) {
        VkDescriptorSetLayoutCreateInfo layoutCreateInfo = {};
        layoutCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layoutCreateInfo.bindingCount = value.size();
        layoutCreateInfo.pBindings = value.data();
        VkDescriptorSetLayout setLayout{};
        if (vkCreateDescriptorSetLayout(context.device, &layoutCreateInfo, NULL, &setLayout) != VK_SUCCESS) {
            logger.error("Failed to create descriptor set layout");
        }

        descriptorSetLayouts[key] = setLayout;
    }
}

void GraphicsPipeline::createPipelineLayout(GraphicsPipelineDescription description) {
    uint32_t pushConstantsLength = description.pushConstantDescriptions.size();
    std::vector<VkPushConstantRange> pushConstantRanges(pushConstantsLength);

    for (int i = 0; i < pushConstantsLength; i++) {
        pushConstantRanges[i].size = description.pushConstantDescriptions[i].size;
        pushConstantRanges[i].offset = 0;
        pushConstantRanges[i].stageFlags = description.pushConstantDescriptions[i].flags;
    }

    VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo = {};
    pipelineLayoutCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutCreateInfo.setLayoutCount = descriptorSetLayouts.size();
    pipelineLayoutCreateInfo.pSetLayouts = descriptorSetLayouts.data();
    pipelineLayoutCreateInfo.pushConstantRangeCount = pushConstantsLength;
    pipelineLayoutCreateInfo.pPushConstantRanges = pushConstantRanges.data();

    if (vkCreatePipelineLayout(context.device, &pipelineLayoutCreateInfo, NULL, &pipelineLayout) != VK_SUCCESS) {
        logger.error("Failed to create pipeline layout!");
    }
}

void GraphicsPipeline::createPipeline(GraphicsPipelineDescription description) {
    VkPipelineShaderStageCreateInfo vertShaderStageCreateInfo = {};
    vertShaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertShaderStageCreateInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertShaderStageCreateInfo.module = description.getVertShader().module;
    vertShaderStageCreateInfo.pName = "main";

    VkPipelineShaderStageCreateInfo fragShaderStageCreateInfo = {};
    fragShaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragShaderStageCreateInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragShaderStageCreateInfo.module = description.getFragShader().module;
    fragShaderStageCreateInfo.pName = "main";

    VkPipelineShaderStageCreateInfo shaderStageCreateInfos[] = {vertShaderStageCreateInfo, fragShaderStageCreateInfo};

    VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamicCreateInfo = {};
    dynamicCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicCreateInfo.dynamicStateCount = sizeof(dynamicStates) / sizeof(dynamicStates[0]);
    dynamicCreateInfo.pDynamicStates = dynamicStates;

    VkPipelineVertexInputStateCreateInfo vertexCreateInfo = {};
    vertexCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    if (!description.vertexInputAttributeDescriptions.empty()) {
        vertexCreateInfo.vertexBindingDescriptionCount = description.vertexInputBindingDescriptions.size();
        vertexCreateInfo.pVertexBindingDescriptions = description.vertexInputBindingDescriptions.data();
        vertexCreateInfo.vertexAttributeDescriptionCount = description.vertexInputAttributeDescriptions.size();
        vertexCreateInfo.pVertexAttributeDescriptions = description.vertexInputAttributeDescriptions.data();
    }

    VkPipelineInputAssemblyStateCreateInfo inputAssemblyCreateInfo = {};
    inputAssemblyCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssemblyCreateInfo.topology = description.topology;
    inputAssemblyCreateInfo.primitiveRestartEnable = VK_FALSE;

    VkPipelineViewportStateCreateInfo viewportCreateInfo = {};
    viewportCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportCreateInfo.pViewports = &description.viewport;
    viewportCreateInfo.viewportCount = 1;
    viewportCreateInfo.pScissors = &description.scissor;
    viewportCreateInfo.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterizationCreateInfo = {};
    rasterizationCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizationCreateInfo.rasterizerDiscardEnable = VK_FALSE;
    rasterizationCreateInfo.polygonMode = description.polygonMode;
    rasterizationCreateInfo.lineWidth = 1.0f;
    rasterizationCreateInfo.cullMode = description.cullMode;
    rasterizationCreateInfo.frontFace = description.frontFace;
    rasterizationCreateInfo.depthBiasEnable = VK_FALSE;
    rasterizationCreateInfo.depthClampEnable = VK_FALSE;

    VkPipelineMultisampleStateCreateInfo multisampleCreateInfo = {};
    multisampleCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampleCreateInfo.sampleShadingEnable = VK_FALSE;
    multisampleCreateInfo.rasterizationSamples = description.rasterizationSamples;

    VkPipelineColorBlendAttachmentState colorBlendAttachment = {};
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlendAttachment.blendEnable = description.blendEnable;

    VkPipelineColorBlendStateCreateInfo colorBlendCreateInfo = {};
    colorBlendCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlendCreateInfo.logicOpEnable = VK_FALSE;
    colorBlendCreateInfo.logicOp = VK_LOGIC_OP_COPY;
    colorBlendCreateInfo.attachmentCount = 1;
    colorBlendCreateInfo.pAttachments = &colorBlendAttachment;

    VkPipelineDepthStencilStateCreateInfo depthStencilCreateInfo = {};
    depthStencilCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencilCreateInfo.depthTestEnable = description.depthTestEnable;
    depthStencilCreateInfo.depthWriteEnable = VK_TRUE;
    depthStencilCreateInfo.depthCompareOp = VK_COMPARE_OP_LESS;
    depthStencilCreateInfo.stencilTestEnable = VK_FALSE;
    depthStencilCreateInfo.depthBoundsTestEnable = VK_FALSE;
    depthStencilCreateInfo.maxDepthBounds = 1.0f;
    depthStencilCreateInfo.minDepthBounds = 0.0f;

    VkGraphicsPipelineCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    createInfo.stageCount = 2;
    createInfo.pStages = shaderStageCreateInfos;
    createInfo.layout = pipelineLayout;
    createInfo.pInputAssemblyState = &inputAssemblyCreateInfo;
    createInfo.pVertexInputState = &vertexCreateInfo;
    createInfo.pRasterizationState = &rasterizationCreateInfo;
    createInfo.pColorBlendState = &colorBlendCreateInfo;
    createInfo.pDynamicState = &dynamicCreateInfo;
    createInfo.pMultisampleState = &multisampleCreateInfo;
    createInfo.pViewportState = &viewportCreateInfo;
    createInfo.renderPass = context.renderPass;
    createInfo.pDepthStencilState = &depthStencilCreateInfo;
    createInfo.subpass = 0;

    if (vkCreateGraphicsPipelines(context.device, NULL, 1, &createInfo, NULL, &pipeline) != VK_SUCCESS) {
        logger.error("Failed to create graphics pipeline");
    }
}