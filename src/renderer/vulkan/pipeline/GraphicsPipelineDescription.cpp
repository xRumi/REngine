#include "resource/types.hpp"
#include "GraphicsPipelineDescription.hpp"

GraphicsPipelineDescription::GraphicsPipelineDescription(VulkanContext& context, ShaderManager& shaderManager, const std::string& type)
: context(context), shaderManager(shaderManager), type(type) {
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = (float)context.platform.width;
    viewport.height = (float)context.platform.height;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    scissor.offset.x = 0;
    scissor.offset.y = 0;
    scissor.extent = (VkExtent2D){.width = static_cast<uint32_t>(context.platform.width), .height = static_cast<uint32_t>(context.platform.height)};

    cullMode = VK_CULL_MODE_BACK_BIT;
    frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    polygonMode = VK_POLYGON_MODE_FILL;
    depthTestEnable = VK_TRUE;
    blendEnable = VK_FALSE;
    rasterizationSamples = context.msaaSamples;
}

ShaderModule& GraphicsPipelineDescription::getVertShader() {
    return shaderManager.getShaderModule(vertShaderName);
}
ShaderModule& GraphicsPipelineDescription::getFragShader() {
    return shaderManager.getShaderModule(fragShaderName);
}

void GraphicsPipelineDescription::createVertexInputBindingDescriptions() {
    vertexInputBindingDescriptions.resize(1);
    vertexInputBindingDescriptions[0].binding = 0;
    vertexInputBindingDescriptions[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    vertexInputBindingDescriptions[0].stride = sizeof(Vertex);
}

void GraphicsPipelineDescription::createVertexInputAttributeDescriptions() {
    vertexInputAttributeDescriptions.resize(7);

    vertexInputAttributeDescriptions[0].binding = 0;
    vertexInputAttributeDescriptions[0].location = 0;
    vertexInputAttributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;
    vertexInputAttributeDescriptions[0].offset = offsetof(Vertex, position);

    vertexInputAttributeDescriptions[1].binding = 0;
    vertexInputAttributeDescriptions[1].location = 1;
    vertexInputAttributeDescriptions[1].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    vertexInputAttributeDescriptions[1].offset = offsetof(Vertex, color);

    vertexInputAttributeDescriptions[2].binding = 0;
    vertexInputAttributeDescriptions[2].location = 2;
    vertexInputAttributeDescriptions[2].format = VK_FORMAT_R32G32_SFLOAT;
    vertexInputAttributeDescriptions[2].offset = offsetof(Vertex, texCoord);

    vertexInputAttributeDescriptions[3].binding = 0;
    vertexInputAttributeDescriptions[3].location = 3;
    vertexInputAttributeDescriptions[3].format = VK_FORMAT_R32G32B32_SFLOAT;
    vertexInputAttributeDescriptions[3].offset = offsetof(Vertex, normal);

    vertexInputAttributeDescriptions[4].binding = 0;
    vertexInputAttributeDescriptions[4].location = 4;
    vertexInputAttributeDescriptions[4].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    vertexInputAttributeDescriptions[4].offset = offsetof(Vertex, tangent);

    vertexInputAttributeDescriptions[5].binding = 0;
    vertexInputAttributeDescriptions[5].location = 5;
    vertexInputAttributeDescriptions[5].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    vertexInputAttributeDescriptions[5].offset = offsetof(Vertex, weights);

    vertexInputAttributeDescriptions[6].binding = 0;
    vertexInputAttributeDescriptions[6].location = 6;
    vertexInputAttributeDescriptions[6].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    vertexInputAttributeDescriptions[6].offset = offsetof(Vertex, joints);
}

void GraphicsPipelineDescription::createPushConstantDescriptions() {
    pushConstantDescriptions.resize(1);
    pushConstantDescriptions[0].size = sizeof(PushConstant0);
    pushConstantDescriptions[0].flags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
}

void GraphicsPipelineDescription::addDescriptorSetLayoutBinding(int set, int descriptorCount, VkDescriptorType descriptorType, VkShaderStageFlags stageFlags) {
    descriptorSetLayoutBindingMap[set];
    auto& layoutBindings = descriptorSetLayoutBindingMap.at(set);

    VkDescriptorSetLayoutBinding layoutBinding{};
    layoutBinding.binding = layoutBindings.size();
    layoutBinding.descriptorCount = descriptorCount;
    layoutBinding.descriptorType = descriptorType;
    layoutBinding.stageFlags = stageFlags;

    layoutBindings.push_back(layoutBinding);
}