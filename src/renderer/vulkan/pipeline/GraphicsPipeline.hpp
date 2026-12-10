#pragma once

#include "GraphicsPipelineDescription.hpp"
#include "renderer/vulkan/VulkanContext.hpp"
#include "renderer/vulkan/resource/MappedDescriptorBuffer.hpp"

class GraphicsPipeline {
public:
    GraphicsPipeline(VulkanContext& context) : context(context) {}
    ~GraphicsPipeline() {};

    void create(GraphicsPipelineDescription description);

private:
    VulkanContext& context;

    VkPipeline pipeline;
    VkPipelineLayout pipelineLayout;
    std::vector<VkDescriptorSetLayout> descriptorSetLayouts;
    std::vector<VkDescriptorSet> descriptorSets;

    MappedDescriptorBuffer frameUBO{context};
    MappedDescriptorBuffer lightUBO{context};
    MappedDescriptorBuffer SSBO_0{context};

    void createDescriptorSetLayouts(GraphicsPipelineDescription description);
    void createPipelineLayout(GraphicsPipelineDescription description);
    void createPipeline(GraphicsPipelineDescription description);
    void createDescriptorSets();
};