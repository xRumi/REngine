#include "PipelineManager.hpp"
#include "core/logger.hpp"
#include "resource/types.hpp"

GraphicsPipeline &PipelineManager::createGraphicsPipeline(GraphicsPipelineDescription &description) {
    GraphicsPipelineType type = description.type;

    if (graphicsPipelineMap.count(type)) {
        logger.error("GraphicsPipeline '%s' already exists", description.typeToString().c_str());
    }

    auto [pair, ok] = graphicsPipelineMap.try_emplace(type, context);

    GraphicsPipeline &graphicsPipeline = pair->second;
    graphicsPipeline.create(description);

    return graphicsPipeline;
}
bool PipelineManager::hasGraphicsPipeline(GraphicsPipelineType type) {
  return graphicsPipelineMap.count(type) != 0;
}
GraphicsPipeline& PipelineManager::getGraphicsPipeline(GraphicsPipelineType type) {
    return graphicsPipelineMap.at(type);
}

void PipelineManager::createDefaultGraphicsPipelines() {
    for (int i = 0; i < (int)GraphicsPipelineType::PIPELINE_TYPE_MAX; i++) {
        GraphicsPipelineType type = (GraphicsPipelineType)i;
        GraphicsPipelineDescription description{context, shaderManager, type};

        VkViewport viewport = {};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = (float)context.platform.width;
        viewport.height = (float)context.platform.height;
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;

        VkRect2D scissor = {};
        scissor.offset.x = 0;
        scissor.offset.y = 0;
        scissor.extent = (VkExtent2D){.width = static_cast<uint32_t>(context.platform.width), .height = static_cast<uint32_t>(context.platform.height)};

        description.viewport = viewport;
        description.scissor = scissor;
        description.cullMode = VK_CULL_MODE_BACK_BIT;
        description.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        description.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        description.polygonMode = VK_POLYGON_MODE_FILL;
        description.depthTestEnable = VK_TRUE;
        description.blendEnable = VK_FALSE;
        description.rasterizationSamples = context.msaaSamples;

        if (type != GraphicsPipelineType::UI) {
            description.createVertexInputBindingDescriptions();
            description.createVertexInputAttributeDescriptions();
            description.createPushConstantDescriptions();
        }

        switch (type) {
            case GraphicsPipelineType::PBR: {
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
                break;
            }
            case GraphicsPipelineType::Wireframe: {
                description.vertShaderName = "wireframe.vert.spv";
                description.fragShaderName = "wireframe.frag.spv";

                description.cullMode = VK_CULL_MODE_NONE;
                description.polygonMode = VK_POLYGON_MODE_LINE;

                description.addDescriptorSetLayoutBinding(0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT);

                auto& pipeline = createGraphicsPipeline(description);

                pipeline.addDescriptorBuffer("frameUBO", 0, 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, sizeof(FrameUBO), MAX_FRAMES_IN_FLIGHT);
                break;
            }
            case GraphicsPipelineType::Unlit: break;
            case GraphicsPipelineType::UI: break;
            case GraphicsPipelineType::PIPELINE_TYPE_MAX: continue;
            default: logger.warn("Unknown default graphics pipeline");
        }
    }
}
