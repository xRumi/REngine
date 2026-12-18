#include "VulkanContext.hpp"
#include "pipeline/PipelineManager.hpp"
#include "resource/Model.hpp"
#include "shader/ShaderManager.hpp"
#include "swapchain/Swapchain.hpp"
#include "resource/Scene.hpp"

class MeshGPUAsset {
public:
    void upload(VulkanContext& context, std::vector<Vertex>& vertices, std::vector<uint32_t> indices) {
        createVertexBuffer(context, vertices, &_vertices.buffer, &_vertices.memory);
        createIndexBuffer(context, indices, &_indices.buffer, &_indices.memory);
    }
    void bind(VkCommandBuffer commandBuffer, MeshGPUAsset** currMGA) {
        if (*currMGA != this) {
            VkDeviceSize offsets[] = {0};
            vkCmdBindVertexBuffers(commandBuffer, 0, 1, &_vertices.buffer, offsets);
            vkCmdBindIndexBuffer(commandBuffer, _indices.buffer, 0, VK_INDEX_TYPE_UINT32);
            *currMGA = this;
        }
    }
private:
    AllocatedBuffer _vertices;
    AllocatedBuffer _indices;
};

class TextureGPUAsset {
public:
    void upload(VulkanContext& context, Texture& texture) {
        _texture.mipLevels = std::floor(std::log2(std::max(texture.width, texture.height))) + 1;
        createTextureImage(context, texture.data, texture.width, texture.height, _texture.mipLevels, &_texture.image, &_texture.imageView, &_texture.memory);
    }
    VkImageView imageView() const noexcept { return _texture.imageView; }
private:
    AllocatedImage _texture;
};

class MaterialGPUAsset {
public:
    void upload(VulkanContext& context, Material& material, GraphicsPipeline& graphicsPipeline, const std::unordered_map<TextureId, TextureGPUAsset>& textureGpuAssetMap);
    void bind(VkCommandBuffer commandBuffer, MaterialGPUAsset** currMGA) {
        if (*currMGA != this) {
            vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, _pipelineLayout, 1, 1, &_descriptorSet, 0, NULL);
            *currMGA = this;
        }
    }
private:
    VkDescriptorSet _descriptorSet;
    VkPipelineLayout _pipelineLayout;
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
    std::unordered_map<TextureId, TextureGPUAsset> textureGpuAssetMap;
    std::unordered_map<MaterialId, MaterialGPUAsset> materialGpuAssetMap;
    std::atomic<Scene*> activeScene{};

    void uploadModel(Model& model);
    void uploadMesh(Mesh& mesh);
    void uploadTexture(Texture& texture);
    void uploadMaterial(Material& material);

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