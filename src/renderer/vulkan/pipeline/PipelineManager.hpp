#pragma once

#include "renderer/vulkan/VulkanContext.hpp"
#include "renderer/vulkan/pipeline/GraphicsPipeline.hpp"
#include "renderer/vulkan/pipeline/GraphicsPipelineDescription.hpp"

#include <unordered_map>

class PipelineManager {
public:
    PipelineManager(VulkanContext& context, ShaderManager& shaderManager) : context(context), shaderManager(shaderManager) {};
    ~PipelineManager() = default;

    void createDefaultGraphicsPipelines();
    GraphicsPipeline& createGraphicsPipeline(GraphicsPipelineDescription& description);

    bool hasGraphicsPipeline(const std::string& type);
    GraphicsPipeline& getGraphicsPipeline(const std::string& type);
    std::size_t getGraphicsPipelineSize() const noexcept { return graphicsPipelineMap.size(); }

    template<typename Func>
    void forEachGraphicsPipeline(Func&& fn) {
        for (auto& [type, pipeline] : graphicsPipelineMap) {
            fn(pipeline);
        }
    }
private:
    VulkanContext& context;
    ShaderManager& shaderManager;

    std::unordered_map<std::string, GraphicsPipeline> graphicsPipelineMap;

    void createPBRPipeline();
    void createWireframePipeline();
};