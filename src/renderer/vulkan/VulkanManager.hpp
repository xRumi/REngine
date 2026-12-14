#include "VulkanContext.hpp"
#include "pipeline/PipelineManager.hpp"
#include "shader/ShaderManager.hpp"
#include "swapchain/Swapchain.hpp"

class VulkanManager {
public:
    VulkanManager(Platform& platform) : platform(platform), context(platform) {};

    std::atomic<bool> ready{};

    void run();
    void setTargetFrameTime(double frameTime);
    void setCamera(Camera camera);

private:
    Platform& platform;
    VulkanContext context;

    ShaderManager shaderManager{context, "./assets/shaders/spv/"};
    Swapchain swapchain{context};
    PipelineManager pipelineManager{context, shaderManager};

    std::atomic<double> targetFrameTime;

    VkBuffer vertexBuffer, indexBuffer;
    VkDeviceMemory vertexBufferMemory, indexBufferMemory;
    void createTestTriangle();

    SharedCamera sharedCamera;

    void prepare();
    void mainLoop();
    void drawFrame(double deltaTime);
    void destroy();

    void recordCommandBuffer(const VkCommandBuffer commandBuffer, uint32_t imageIndex, double deltaTime);
    void updateFrameUBO(double deltaTime);

    void createInstanceAndSurface();
    void pickPhysicalDevice();
    void createLogicalDevice();
    void createSwapchain();
    void createRenderPass();
    void createCommandPool();
    void createCommandBuffers();
    void createColorResources();
    void createDepthResources();
    void createFramebuffers();
    void createSyncObjects();
    void createDescriptorPool();

    void recreateSwapchain();
};