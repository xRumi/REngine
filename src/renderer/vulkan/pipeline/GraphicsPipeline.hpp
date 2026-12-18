#pragma once

#include "GraphicsPipelineDescription.hpp"
#include "renderer/vulkan/VulkanContext.hpp"
#include "renderer/vulkan/resource/MappedDescriptorBuffer.hpp"

class GraphicsPipeline {
public:
    GraphicsPipeline(VulkanContext& context) : context(context) {}
    ~GraphicsPipeline() {};

    void create(GraphicsPipelineDescription description);
    void addDescriptorBuffer(const std::string& name, int set, int binding, VkDescriptorType descriptorType, VkDeviceSize size, int count);
    void* getDescriptorBuffer(const std::string& name, int index);
    void bind(VkCommandBuffer commandBuffer, GraphicsPipeline** currPipeline);

    VkPipeline getPipeline();
    VkPipelineLayout getPipelineLayout();
    VkDescriptorSetLayout getDescriptorSetLayout(int index);
private:
    Logger logger{"GraphicsPipeline"};
    VulkanContext& context;

    VkPipeline pipeline;
    VkPipelineLayout pipelineLayout;
    std::vector<VkDescriptorSetLayout> descriptorSetLayouts;

    std::unordered_map<std::string, MappedDescriptorBuffer> descriptorBufferMap;
    std::unordered_map<std::string, int> descriptorBufferNameToSetIndexMap;

    void createDescriptorSetLayouts(GraphicsPipelineDescription description);
    void createPipelineLayout(GraphicsPipelineDescription description);
    void createPipeline(GraphicsPipelineDescription description);
};