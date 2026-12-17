#include "VulkanContext.hpp"
#include "pipeline/PipelineManager.hpp"
#include "resource/Model.hpp"
#include "shader/ShaderManager.hpp"
#include "swapchain/Swapchain.hpp"
#include "resource/Scene.hpp"

struct MeshGPUAsset {
    AllocatedBuffer vertex;
    AllocatedBuffer indices;
    void bind(VkCommandBuffer commandBuffer, MeshGPUAsset** currMGA) {
        if (*currMGA != this) {
            VkDeviceSize offsets[] = {0};
            vkCmdBindVertexBuffers(commandBuffer, 0, 1, &vertex.buffer, offsets);
            vkCmdBindIndexBuffer(commandBuffer, indices.buffer, 0, VK_INDEX_TYPE_UINT32);
            *currMGA = this;
        }
    }
};

class VulkanManager {
public:
    VulkanManager(Platform& platform) : platform(platform), context(platform) {};

    std::atomic<bool> ready{};

    void run();
    void setTargetFrameTime(double frameTime);
    void setActiveScene(Scene& scene);

private:
    Logger logger{"VulkanManager"};

    Platform& platform;
    VulkanContext context;

    ShaderManager shaderManager{context, "./assets/shaders/spv/"};
    Swapchain swapchain{context};
    PipelineManager pipelineManager{context, shaderManager};

    std::atomic<double> targetFrameTime{};

    VkBuffer vertexBuffer, indexBuffer;
    VkDeviceMemory vertexBufferMemory, indexBufferMemory;
    void createTestTriangle();

    // External resouces & management
    std::unordered_map<MeshId, MeshGPUAsset> meshGpuAssetMap;
    std::atomic<Scene*> activeScene{};

    void uploadModel(Model& model);
    void uploadMesh(Mesh& mesh);

    // Internal functions
    void prepare();
    void mainLoop();
    void drawFrame(double deltaTime);
    void destroy();

    void recordCommandBuffer(const VkCommandBuffer commandBuffer, uint32_t imageIndex, double deltaTime);
    void updateFrameUBO(double deltaTime, GraphicsPipeline& pipeline);
    void drawScene(const VkCommandBuffer commandBuffer, Scene& scene, double deltaTime);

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