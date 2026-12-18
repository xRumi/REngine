#pragma once

#include "resource/types.hpp"
#include "vulkan/vulkan_core.h"
#include "platform/platform.hpp"
#include <chrono>
#include <vector>

#define MAX_FRAMES_IN_FLIGHT 2
#define MAX_UI_CHARACTERS 65536

struct AllocatedBuffer {
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
};

struct AllocatedImage {
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView imageView = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkExtent3D extent{};
    uint32_t mipLevels;
};

struct SwapchainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities;
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> presentModes;
    bool isComplete{};
};

struct QueueFamilyIndices {
    int32_t graphicsFamily{};
    int32_t presentFamily{};
    bool isComplete{};
};

class VulkanContext {
public:
    VulkanContext(Platform& platform) : platform(platform) {};
    ~VulkanContext() = default;

    Platform& platform;

    QueueFamilyIndices queueFamilyIndices;
    SwapchainSupportDetails swapchainSupportDetails;
    VkSampleCountFlagBits msaaSamples;

    VkInstance instance;
    VkSurfaceKHR surface;
    VkPhysicalDevice physicalDevice;
    VkDevice device;
    VkQueue graphicsQueue, presentQueue;

    /* Swapchain related */
    VkSwapchainKHR swapchain;
    std::vector<VkImage> swapchainImages;
    std::vector<VkImageView> swapchainImageViews;
    VkFormat swapchainImageFormat;
    VkExtent2D swapchainImageExtent;

    VkFormat depthFormat;
    VkRenderPass renderPass;
    VkCommandPool commandPool;
    std::vector<VkCommandBuffer> commandBuffers;
    VkImage colorImage, depthImage;
    VkImageView colorImageView, depthImageView;
    VkDeviceMemory colorImageMemory, depthImageMemory;
    std::vector<VkFramebuffer> framebuffers;
    VkDescriptorPool descriptorPool;

    VkSampler textureSampler;

    std::vector<VkSemaphore> imageAvailableSemaphores;
    std::vector<VkSemaphore> renderFinishedSemaphores;
    std::vector<VkFence> inFlightFences;

    std::chrono::steady_clock::time_point startTime{std::chrono::steady_clock::now()};
    int currentFrame{0};

private:
};

/* Vulkan Resouces */
uint32_t findMemoryType(VulkanContext& context, uint32_t typeFilter, VkMemoryPropertyFlags properties);
void createImage(VulkanContext& context, uint32_t width, uint32_t height, VkFormat format, uint32_t mipLevels, VkSampleCountFlagBits sampleCount, VkImageTiling tiling, VkImageUsageFlags usage, VkMemoryPropertyFlags properties, VkImage* image, VkDeviceMemory* imageMemory);
void createImageView(VulkanContext& context, VkImageView* imageView, VkImage image, VkFormat imageFormat, uint32_t mipLevels, VkImageAspectFlags imageAspect);

VkCommandBuffer beginSingleTimeCommands(VulkanContext& context);
void endSingleTimeCommands(VulkanContext& context, VkCommandBuffer commandBuffer);
void transitionImageLayout(VulkanContext& context, VkImage image, VkFormat format, uint32_t mipLevels,VkImageLayout oldLayout, VkImageLayout newLayout);
void copyBufferToImage(VulkanContext& context, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);

void createBuffer(VulkanContext& context, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer* buffer, VkDeviceMemory* bufferMemory);
void copyBuffer(VulkanContext& context, VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);

void createVertexBuffer(VulkanContext& context, std::vector<Vertex> vertices, VkBuffer* vertexBuffer, VkDeviceMemory* vertexBufferMemory);
void createIndexBuffer(VulkanContext& context, std::vector<uint32_t> indices, VkBuffer* indexBuffer, VkDeviceMemory* indexBufferMemory);

void createTextureImage(VulkanContext& context, void* pixels, uint32_t width, uint32_t height, uint32_t mipLevels, VkImage* textureImage, VkImageView* textureImageView, VkDeviceMemory* textureImageMemory);
void generateMipmaps(VulkanContext& context, VkImage image, uint32_t width, uint32_t height, VkFormat format, uint32_t mipLevels);
void createTextureSampler(VulkanContext& context, VkSampler* textureSampler);

typedef struct PipelineOptionPushConstant {
    VkDeviceSize size;
    VkShaderStageFlags flags;
} PipelineOptionPushConstant;
typedef struct PipelineOptions {
    const char* vertShaderPath;
    const char* fragShaderPath;
    std::vector<VkVertexInputBindingDescription> vertexBindingDescriptions;
    std::vector<VkVertexInputAttributeDescription> vertexAttributeDescriptions;
    std::vector<VkDescriptorSetLayout> descriptorSetLayouts;
    std::vector<PipelineOptionPushConstant> pushConstants;
    VkViewport viewport;
    VkRect2D scissor;
    VkCullModeFlags cullMode;
    VkFrontFace frontFace;
    VkPrimitiveTopology topology;
    VkPolygonMode polygonMode;
    VkBool32 depthTestEnable, blendEnable;
    VkSampleCountFlagBits rasterizationSamples;
    VkRenderPass renderPass;
} PipelineOptions;

void createGraphicsPipline(VkDevice device, PipelineOptions options, VkPipeline* pipeline, VkPipelineLayout* pipelineLayout);
void createCommonPipelines(VulkanContext& context);