#include "PipelineManager.hpp"
#include "resource/types.hpp"

GraphicsPipeline &PipelineManager::createGraphicsPipeline(GraphicsPipelineDescription &description) {
    if (graphicsPipelineMap.count(description.type)) {
        logger.error("Pipeline '%s' already exists", description.type.c_str());
    }

    auto [pair, ok] = graphicsPipelineMap.try_emplace(description.type, context);

    GraphicsPipeline &graphicsPipeline = pair->second;
    graphicsPipeline.create(description);

    return graphicsPipeline;
}
bool PipelineManager::hasGraphicsPipeline(const std::string& type) {
  return graphicsPipelineMap.count(type) != 0;
}
GraphicsPipeline& PipelineManager::getGraphicsPipeline(const std::string& type) {
    return graphicsPipelineMap.at(type);
}

void PipelineManager::createDefaultGraphicsPipelines() {
    createPBRPipeline();
    createWireframePipeline();
}

void PipelineManager::createPBRPipeline() {
    GraphicsPipelineDescription description{context, shaderManager, "PBR"};

    description.createVertexInputBindingDescriptions();
    description.createVertexInputAttributeDescriptions();
    description.createPushConstantDescriptions();

    description.vertShaderName = "default.vert.spv";
    description.fragShaderName = "default.frag.spv";

    description.addDescriptorSetLayoutBinding(0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT);
    description.addDescriptorSetLayoutBinding(0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT);
    description.addDescriptorSetLayoutBinding(1, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT);
    description.addDescriptorSetLayoutBinding(1, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT);
    description.addDescriptorSetLayoutBinding(1, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT);
    description.addDescriptorSetLayoutBinding(2, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_VERTEX_BIT);

    auto& pipeline = createGraphicsPipeline(description);

    pipeline.addDescriptorBuffer("frameUBO", 0, 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, sizeof(FrameUBO), MAX_FRAMES_IN_FLIGHT);
    pipeline.addDescriptorBuffer("lightUBO", 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, sizeof(LightUBO), MAX_FRAMES_IN_FLIGHT);
}
void PipelineManager::createWireframePipeline() {
    GraphicsPipelineDescription description{context, shaderManager, "Wireframe"};

    description.createVertexInputBindingDescriptions();
    description.createVertexInputAttributeDescriptions();
    description.createPushConstantDescriptions();

    description.vertShaderName = "wireframe.vert.spv";
    description.fragShaderName = "wireframe.frag.spv";
    description.cullMode = VK_CULL_MODE_NONE;
    description.polygonMode = VK_POLYGON_MODE_LINE;

    description.addDescriptorSetLayoutBinding(0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT);

    auto& pipeline = createGraphicsPipeline(description);

    pipeline.addDescriptorBuffer("frameUBO", 0, 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, sizeof(FrameUBO), MAX_FRAMES_IN_FLIGHT);
}