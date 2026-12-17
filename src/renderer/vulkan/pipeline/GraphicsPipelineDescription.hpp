#pragma once

#include "renderer/vulkan/VulkanContext.hpp"
#include "renderer/vulkan/shader/ShaderManager.hpp"

class GraphicsPipelineDescription {
public:
    GraphicsPipelineDescription(VulkanContext& context, ShaderManager& shaderManager, const std::string& type);
    ~GraphicsPipelineDescription() = default;

    ShaderModule& getVertShader();
    ShaderModule& getFragShader();

    struct PushConstantDescription {
        VkDeviceSize size;
        VkShaderStageFlags flags;
    };

    std::string type;

    std::string vertShaderName, fragShaderName;
    VkViewport viewport;
    VkRect2D scissor;
    VkCullModeFlags cullMode;
    VkFrontFace frontFace;
    VkPrimitiveTopology topology;
    VkPolygonMode polygonMode;
    VkBool32 depthTestEnable, blendEnable;
    VkSampleCountFlagBits rasterizationSamples;

    std::vector<VkVertexInputBindingDescription> vertexInputBindingDescriptions;
    std::vector<VkVertexInputAttributeDescription> vertexInputAttributeDescriptions;
    std::vector<PushConstantDescription> pushConstantDescriptions;

    std::unordered_map<int, std::vector<VkDescriptorSetLayoutBinding>> descriptorSetLayoutBindingMap;

    void createVertexInputBindingDescriptions();
    void createVertexInputAttributeDescriptions();
    void createPushConstantDescriptions();
    void addDescriptorSetLayoutBinding(int set, int descriptorCount, VkDescriptorType descriptorType, VkShaderStageFlags stageFlags);
private:
    VulkanContext& context;
    ShaderManager& shaderManager;
};
