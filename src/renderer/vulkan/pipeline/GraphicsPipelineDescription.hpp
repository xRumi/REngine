#pragma once

#include "renderer/vulkan/VulkanContext.hpp"
#include "renderer/vulkan/shader/ShaderManager.hpp"

enum class GraphicsPipelineType {
    PBR,
    Wireframe,
    Unlit,
    UI,
    PIPELINE_TYPE_MAX
};

class GraphicsPipelineDescription {
public:
    GraphicsPipelineDescription(VulkanContext& context, ShaderManager& shaderManager, GraphicsPipelineType type) :
        context(context), shaderManager(shaderManager), type(type) {};
    ~GraphicsPipelineDescription() = default;

    ShaderModule& getVertShader();
    ShaderModule& getFragShader();

    std::string typeToString();

    struct PushConstantDescription {
        VkDeviceSize size;
        VkShaderStageFlags flags;
    };

    GraphicsPipelineType type;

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
