#include "VulkanManager.hpp"
#include <cstring>
#include <thread>
#include "glm/ext/matrix_clip_space.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "resource/Model.hpp"
#include "resource/types.hpp"
#include "tracy/Tracy.hpp"

void VulkanManager::run() {
    prepare();
    mainLoop();
    destroy();
}

void VulkanManager::setTargetFrameTime(float frameTime) {
    targetFrameTime = frameTime;
}
void VulkanManager::setActiveScene(Scene& scene) { activeScene = &scene; }

void VulkanManager::createTestTriangle() {
    std::vector<Vertex> vertices(3);

    float distance = -5;

    vertices[0].position = {0.5, 0, distance};
    vertices[0].color = {1, 0, 0, 1};

    vertices[1].position = {0, 0.5, distance};
    vertices[1].color = {1, 1, 1, 1};

    vertices[2].position = {-0.5, 0, distance};
    vertices[2].color = {1, 1, 0, 1};

    std::vector<uint32_t> indices = {0, 1, 2};

    createVertexBuffer(context, vertices, &vertexBuffer, &vertexBufferMemory);
    createIndexBuffer(context, indices, &indexBuffer, &indexBufferMemory);
}

void VulkanManager::prepare() {
    createInstanceAndSurface();
    pickPhysicalDevice();
    createLogicalDevice();
    createSwapchain();
    createRenderPass();
    createCommandPool();
    createCommandBuffers();
    createColorResources();
    createDepthResources();
    createFramebuffers();
    createSyncObjects();
    createDescriptorPool();

    shaderManager.createShaderModules();
    pipelineManager.createDefaultGraphicsPipelines();

    createTextureSampler(context, &context.textureSampler);
    createTestTriangle();

    ready = true;
    ready.notify_all();
}

void VulkanManager::destroy() {
    vkDeviceWaitIdle(context.device);
}

void VulkanManager::mainLoop() {
    // Tracy
    tracy::SetThreadName("Renderer Thread");

    auto lastFrameTime = std::chrono::steady_clock::now();
    while (!platform.windowClosed) {
        auto currentFrameTime = std::chrono::steady_clock::now();
        std::chrono::duration<float> dt = currentFrameTime - lastFrameTime;

        {
            ZoneScopedN("RendererLoop")
            drawFrame(dt.count());
        }

        {
            ZoneScopedN("RendererLoop_sleep")
            std::chrono::duration<float> frameTime = std::chrono::steady_clock::now() - currentFrameTime;
            if (frameTime.count() < targetFrameTime) {
                std::this_thread::sleep_for(std::chrono::duration<float>(targetFrameTime - frameTime.count()));
            }
        }

        lastFrameTime = currentFrameTime;
        FrameMark;
    }

    logger.info("Window closed");
}

void VulkanManager::updateFrameUBO(float dt, GraphicsPipeline& pipeline) {
    float elapsedTime = std::chrono::duration<float>(std::chrono::steady_clock::now() - context.startTime).count();
    (void)elapsedTime;

    Camera camera = activeScene.load()->camera();

    FrameUBO frameUBO = {};
    frameUBO.projection = glm::perspectiveRH_ZO(glm::radians(45.f), static_cast<float>(context.swapchainImageExtent.width) / context.swapchainImageExtent.height, .1f, 100.f);
    frameUBO.view = glm::lookAtRH(camera.position, camera.position + camera.front, glm::vec3(0.f, 1.f, 0.f));
    frameUBO.cameraPos = glm::vec4(camera.position, 0);

    if (void* framePtr = pipeline.getDescriptorBuffer("frameUBO", context.currentFrame)) {
        memcpy(framePtr, &frameUBO, sizeof(FrameUBO));
    }
}

void VulkanManager::uploadModel(Model& model) {
    model.forEachMesh([this](Mesh& mesh) {
        uploadMesh(mesh);
    });

    model.forEachTexture([this](Texture& texture) {
        uploadTexture(texture);
    });
    model.forEachMaterial([this](Material& material) {
        uploadMaterial(material);
    });

    model.uploaded = true;
    model.uploaded.notify_all();
}

void VulkanManager::uploadMesh(Mesh& mesh) {
    MeshGPUAsset mga;
    mga.upload(context, mesh.vertices, mesh.indices);
    meshGpuAssetMap[mesh.id] = mga;
}

void VulkanManager::uploadTexture(Texture &texture) {
    TextureGPUAsset tga;
    tga.upload(context, texture);
    textureGpuAssetMap[texture.id] = tga;
}
void VulkanManager::uploadMaterial(Material &material) {
    MaterialGPUAsset mga;
    GraphicsPipeline& pipeline = pipelineManager.getGraphicsPipeline(material.pipelineType);
    mga.upload(context, material, pipeline, textureGpuAssetMap);
    materialGpuAssetMap[material.id] = mga;
}

void VulkanManager::drawScene(const VkCommandBuffer commandBuffer, Scene& scene, float dt) {
    GraphicsPipeline* currPipeline = nullptr;
    MeshGPUAsset* currMGA = nullptr;

    scene.forEachEntity([&](Entity& entity) {
        if (ModelEntity* modelEntity = dynamic_cast<ModelEntity*>(&entity)) {
            // Skip entity if not visible.
            if (!modelEntity->visible) return;
            Model& model = modelEntity->model;

            // Upload model to GPU.
            if (!model.uploaded) uploadModel(model);

            // Render every renderable nodes.
            model.forEachNode([&](Node& node) {
                if (!node.visible) return;
                if (!node.mesh) return;

                std::string pipelineType = "PBR";

                if (activeScene.load()->settings().wireframe) {
                    pipelineType = "Wireframe";
                }

                if (!pipelineManager.hasGraphicsPipeline(pipelineType)) return;
                GraphicsPipeline& graphicsPipeline = pipelineManager.getGraphicsPipeline(pipelineType);

                updateFrameUBO(dt, graphicsPipeline);

                graphicsPipeline.bind(commandBuffer, &currPipeline);
                MeshGPUAsset& mga = meshGpuAssetMap.at(node.mesh->id);
                mga.bind(commandBuffer, &currMGA);

                PushConstant0 pushConstant0{};
                pushConstant0.model = modelEntity->transform();
                pushConstant0.node = node.transform();

                if (node.animated) {
                    pushConstant0.node = modelEntity->getAnimatedNodeTransform(node.id);
                }

                vkCmdPushConstants(commandBuffer, graphicsPipeline.getPipelineLayout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PushConstant0), &pushConstant0);

                MaterialGPUAsset* currMGA = nullptr;
                for (auto& p : node.mesh->primitives) {
                    if (p.material && p.material->pipelineType == pipelineType) {
                        MaterialGPUAsset& mga = materialGpuAssetMap.at(p.material->id);
                        mga.bind(commandBuffer, &currMGA);
                    }
                    vkCmdDrawIndexed(commandBuffer, p.indexCount, 1, p.startIndex, 0, 0);
                }
            });
        }
    });
}

void VulkanManager::recordCommandBuffer(const VkCommandBuffer commandBuffer, uint32_t imageIndex, float dt) {
    VkCommandBufferBeginInfo beginInfo = {};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
        logger.error("Failed to begin command buffer");
    }

    std::vector<VkClearValue> clearColors = {
        {.color = {{0.0f, 0.0f, 0.0f, 1.0f}}},
        {.depthStencil = {1.0f, 0}}
    };

    VkRenderPassBeginInfo renderPassInfo = {};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = context.renderPass;
    renderPassInfo.framebuffer = context.framebuffers[imageIndex];
    renderPassInfo.renderArea.offset = (VkOffset2D){0, 0};
    renderPassInfo.renderArea.extent = context.swapchainImageExtent;
    renderPassInfo.clearValueCount = clearColors.size();
    renderPassInfo.pClearValues = clearColors.data();
    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport = {};
    viewport.x = 0.0f;
    viewport.y = static_cast<float>(platform.height);
    viewport.width = static_cast<float>(platform.width);
    viewport.height = -static_cast<float>(platform.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

    VkRect2D scissor = {};
    scissor.offset = (VkOffset2D){};
    scissor.extent = context.swapchainImageExtent;
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    // draw something

    Scene* scenePtr = activeScene;
    if (scenePtr) drawScene(commandBuffer, *scenePtr, dt);

    // draw end

    vkCmdEndRenderPass(commandBuffer);

    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
        logger.error("Failed to record command buffer");
    }
}

void VulkanManager::drawFrame(float dt) {
    vkWaitForFences(context.device, 1, &context.inFlightFences[context.currentFrame], VK_TRUE, UINT32_MAX);

    uint32_t imageIndex;
    VkResult result = vkAcquireNextImageKHR(context.device, context.swapchain, UINT32_MAX, context.imageAvailableSemaphores[context.currentFrame], VK_NULL_HANDLE, &imageIndex);
    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapchain();
        platform.windowResized = false;
        return;
    } else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        logger.error("Failed to acquire next swapchain image");
    }

    vkResetFences(context.device, 1, &context.inFlightFences[context.currentFrame]);
    vkResetCommandBuffer(context.commandBuffers[context.currentFrame], 0);
    recordCommandBuffer(context.commandBuffers[context.currentFrame], imageIndex, dt);

    VkPipelineStageFlags waitStage[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
    VkSubmitInfo submitInfo = {};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &context.commandBuffers[context.currentFrame];
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = &context.imageAvailableSemaphores[context.currentFrame];
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = &context.renderFinishedSemaphores[imageIndex];
    submitInfo.pWaitDstStageMask = waitStage;

    if (vkQueueSubmit(context.graphicsQueue, 1, &submitInfo, context.inFlightFences[context.currentFrame]) != VK_SUCCESS) {
        logger.error("Failed to submit draw command to queue");
    }

    VkPresentInfoKHR presentInfo = {};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &context.renderFinishedSemaphores[imageIndex];
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &context.swapchain;
    presentInfo.pImageIndices = &imageIndex;
    presentInfo.pResults = NULL;

    result = vkQueuePresentKHR(context.presentQueue, &presentInfo);
    if (platform.windowResized || result == VK_SUBOPTIMAL_KHR || result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapchain();
        platform.windowResized = false;
        return;
    } else if (result != VK_SUCCESS) {
        logger.error("Failed to present swapchain image");
    }

    context.currentFrame = (context.currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

const std::vector<const char*> instanceLayers = {
    #ifndef NDEBUG
        "VK_LAYER_KHRONOS_validation",
    #endif
};
const std::vector<const char*> deviceExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_MAINTENANCE1_EXTENSION_NAME};

void VulkanManager::createInstanceAndSurface() {
    // Create instance.
    VkApplicationInfo appInfo = {};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "REngine";
    appInfo.pEngineName = "REngine";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_0;

    uint32_t extCount;
    const char** exts = glfwGetRequiredInstanceExtensions(&extCount);

    VkInstanceCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledLayerCount = instanceLayers.size();
    createInfo.ppEnabledLayerNames = instanceLayers.data();
    createInfo.enabledExtensionCount = extCount;
    createInfo.ppEnabledExtensionNames = exts;

    VkResult result;
    if ((result = vkCreateInstance(&createInfo, NULL, &context.instance)) != VK_SUCCESS) {
        logger.error("Failed to create vk instance, err = %d", result);
    }

    // Create surface.
    if (glfwCreateWindowSurface(context.instance, platform.window, NULL, &context.surface) != VK_SUCCESS) {
        logger.error("Failed to create window surface");
    }
}

QueueFamilyIndices findQueueFamilyIndices(VulkanContext& context, VkPhysicalDevice device) {
    QueueFamilyIndices familyIndices = {-1, -1, false};
    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, NULL);
    std::vector<VkQueueFamilyProperties> queueFamilyProperties(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilyProperties.data());
    for (uint32_t i = 0; i < queueFamilyCount; i++) {
        if (queueFamilyProperties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) familyIndices.graphicsFamily = i;
        VkBool32 presentFamily = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, i, context.surface, &presentFamily);
        if (presentFamily) familyIndices.presentFamily = i;
        if (familyIndices.graphicsFamily >= 0 && familyIndices.presentFamily >= 0) {
            familyIndices.isComplete = true;
            break;
        }
    }
    return familyIndices;
}

SwapchainSupportDetails findSwapchainSupportDetails(VulkanContext& context, VkPhysicalDevice device) {
    SwapchainSupportDetails details = {};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, context.surface, &details.capabilities);
    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, context.surface, &formatCount, NULL);
    details.formats = std::vector<VkSurfaceFormatKHR>(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, context.surface, &formatCount, details.formats.data());
    uint32_t presentModeCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, context.surface, &presentModeCount, NULL);
    details.presentModes = std::vector<VkPresentModeKHR>(presentModeCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, context.surface, &presentModeCount, details.presentModes.data());
    if (formatCount > 0 && presentModeCount > 0) details.isComplete = true;

    return details;
}
VkSampleCountFlagBits getMaxUsableSampleCount(VulkanContext& context) {
    VkPhysicalDeviceProperties physicalDeviceProperties;
    vkGetPhysicalDeviceProperties(context.physicalDevice, &physicalDeviceProperties);

    VkSampleCountFlags counts = physicalDeviceProperties.limits.framebufferColorSampleCounts & physicalDeviceProperties.limits.framebufferDepthSampleCounts;
    if (counts & VK_SAMPLE_COUNT_64_BIT) { return VK_SAMPLE_COUNT_64_BIT; }
    if (counts & VK_SAMPLE_COUNT_32_BIT) { return VK_SAMPLE_COUNT_32_BIT; }
    if (counts & VK_SAMPLE_COUNT_16_BIT) { return VK_SAMPLE_COUNT_16_BIT; }
    if (counts & VK_SAMPLE_COUNT_8_BIT) { return VK_SAMPLE_COUNT_8_BIT; }
    if (counts & VK_SAMPLE_COUNT_4_BIT) { return VK_SAMPLE_COUNT_4_BIT; }
    if (counts & VK_SAMPLE_COUNT_2_BIT) { return VK_SAMPLE_COUNT_2_BIT; }

    return VK_SAMPLE_COUNT_1_BIT;
}

void VulkanManager::pickPhysicalDevice() {
    // Get physical devices
    uint32_t physicalDeviceCount = 0;
    vkEnumeratePhysicalDevices(context.instance, &physicalDeviceCount, NULL);

    std::vector<VkPhysicalDevice> physicalDevices(physicalDeviceCount);
    vkEnumeratePhysicalDevices(context.instance, &physicalDeviceCount, physicalDevices.data());

    // Find the best GPU
    logger.trace("Found %ld physical devices:", physicalDeviceCount);
    uint32_t maxScore = 0;
    VkPhysicalDevice pickedDevice = VK_NULL_HANDLE;
    const char* pickedDeviceName = NULL;
    SwapchainSupportDetails pickedSwapchainDetails;

    QueueFamilyIndices pickedQueueFamily;
    for (uint32_t i = 0; i < physicalDeviceCount; i++) {
        VkPhysicalDevice device = physicalDevices[i];
        VkPhysicalDeviceProperties properties;
        VkPhysicalDeviceFeatures features;
        vkGetPhysicalDeviceProperties(device, &properties);
        vkGetPhysicalDeviceFeatures(device, &features);
        logger.trace("\t%s", properties.deviceName);

        QueueFamilyIndices familyIndices = findQueueFamilyIndices(context, device);
        if (!familyIndices.isComplete) continue;

        // check for required device extension support
        uint32_t deviceExtensionsCount;
        vkEnumerateDeviceExtensionProperties(device, NULL, &deviceExtensionsCount, NULL);
        std::vector<VkExtensionProperties> extensions(deviceExtensionsCount);
        vkEnumerateDeviceExtensionProperties(device, NULL, &deviceExtensionsCount, extensions.data());
        uint32_t requiredDeviceExtensionsCount = deviceExtensions.size();
        bool allExtensionFound = true;
        for (uint32_t i = 0; i < requiredDeviceExtensionsCount; i++) {
            bool found = false;
            for (uint32_t j = 0; j < deviceExtensionsCount; j++)
                if (strcmp(deviceExtensions[i], extensions[j].extensionName) == 0) {
                    found = true;
                }
            if (!found) {
                allExtensionFound = false; 
            }
        }
        if (!allExtensionFound) continue;

        SwapchainSupportDetails swapchainDetails = findSwapchainSupportDetails(context, device);
        if (!swapchainDetails.isComplete) continue;

        int score = properties.limits.maxImageDimension2D;
        if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) score += 1000;
        if (score > maxScore) {
            pickedDevice = device;
            pickedDeviceName = properties.deviceName;
            pickedQueueFamily = familyIndices;
            pickedSwapchainDetails = swapchainDetails;
            maxScore = score;
        }
    }

    if (pickedDevice != VK_NULL_HANDLE) {
        logger.info("Physical Device \"%s\" selected", pickedDeviceName);
        context.physicalDevice = pickedDevice;
        context.queueFamilyIndices = pickedQueueFamily;
        context.swapchainSupportDetails = pickedSwapchainDetails;
        context.msaaSamples = getMaxUsableSampleCount(context);
    } else {
        logger.error("Failed to select Physical Device");
    }
}

void VulkanManager::createLogicalDevice() {
    const float queuePriority = 1.0f;

    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;

    VkDeviceQueueCreateInfo graphicsFamilyQueue = {};
    graphicsFamilyQueue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    graphicsFamilyQueue.queueCount = 1;
    graphicsFamilyQueue.queueFamilyIndex = context.queueFamilyIndices.graphicsFamily;
    graphicsFamilyQueue.pQueuePriorities = &queuePriority;

    queueCreateInfos.push_back(graphicsFamilyQueue);

    if (context.queueFamilyIndices.graphicsFamily != context.queueFamilyIndices.presentFamily) {
        VkDeviceQueueCreateInfo presentFamilyQueue = {};
        presentFamilyQueue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        presentFamilyQueue.queueCount = 1;
        presentFamilyQueue.queueFamilyIndex = context.queueFamilyIndices.presentFamily;
        presentFamilyQueue.pQueuePriorities = &queuePriority;
        queueCreateInfos.push_back(presentFamilyQueue);
    }

    VkPhysicalDeviceFeatures features = {};
    features.samplerAnisotropy = true;
    features.fillModeNonSolid = true;

    VkDeviceCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.pQueueCreateInfos = queueCreateInfos.data();
    createInfo.queueCreateInfoCount = queueCreateInfos.size();
    createInfo.ppEnabledExtensionNames = deviceExtensions.data();
    createInfo.enabledExtensionCount = deviceExtensions.size();
    createInfo.pEnabledFeatures = &features;
    if (vkCreateDevice(context.physicalDevice, &createInfo, NULL, &context.device) != VK_SUCCESS) {
        logger.error("Failed to create vulkan device");
    }
    vkGetDeviceQueue(context.device, context.queueFamilyIndices.graphicsFamily, 0, &context.graphicsQueue);
    vkGetDeviceQueue(context.device, context.queueFamilyIndices.presentFamily, 0, &context.presentQueue);
}


void VulkanManager::createSwapchain() {
    swapchain.create();
}

VkFormat findSupportedFormat(VulkanContext& context, VkFormat* candidates, uint32_t formatCount, VkImageTiling tiling, VkFormatFeatureFlags features) {
    for (int32_t i = 0; i < formatCount; i++) {
        VkFormat format = candidates[i];
        VkFormatProperties properties = {};
        vkGetPhysicalDeviceFormatProperties(context.physicalDevice, format, &properties);
        if (tiling == VK_IMAGE_TILING_LINEAR && (properties.linearTilingFeatures & features) == features) return format;
        else if (tiling == VK_IMAGE_TILING_OPTIMAL && (properties.optimalTilingFeatures & features) == features) return format;
    }
    logger.error("Failed to find supported format");
    return candidates[0];
}


void VulkanManager::createRenderPass() {
    VkAttachmentDescription colorAttachment = {};
    colorAttachment.format = context.swapchainImageFormat;
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorAttachment.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.samples = context.msaaSamples;

    VkFormat formatChoice[] = {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT};
    context.depthFormat = findSupportedFormat(context, formatChoice, sizeof(formatChoice) / sizeof(formatChoice[0]), VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);

    VkAttachmentDescription depthAttachment = {};
    depthAttachment.format = context.depthFormat;
    depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depthAttachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    depthAttachment.samples = context.msaaSamples;

    VkAttachmentDescription colorAttachmentResolve = {};
    colorAttachmentResolve.format = context.swapchainImageFormat;
    colorAttachmentResolve.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachmentResolve.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachmentResolve.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachmentResolve.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAttachmentResolve.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorAttachmentResolve.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    colorAttachmentResolve.samples = VK_SAMPLE_COUNT_1_BIT;

    VkAttachmentReference colorAttachmentRef = {};
    colorAttachmentRef.attachment = 0;
    colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkAttachmentReference depthAttachmentRef = {};
    depthAttachmentRef.attachment = 1;
    depthAttachmentRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference colorAttachmentResolveRef = {};
    colorAttachmentResolveRef.attachment = 2;
    colorAttachmentResolveRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpass = {};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorAttachmentRef;
    subpass.pDepthStencilAttachment = &depthAttachmentRef;
    subpass.pResolveAttachments = &colorAttachmentResolveRef;

    VkSubpassDependency dependency = {};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    dependency.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    dependency.dstSubpass = 0;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    VkAttachmentDescription attachments[] = {colorAttachment, depthAttachment, colorAttachmentResolve};

    VkRenderPassCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    createInfo.attachmentCount = sizeof(attachments) / sizeof(attachments[0]);
    createInfo.pAttachments = attachments;
    createInfo.subpassCount = 1;
    createInfo.pSubpasses = &subpass;
    createInfo.dependencyCount = 1;
    createInfo.pDependencies = &dependency;

    if (vkCreateRenderPass(context.device, &createInfo, NULL, &context.renderPass) != VK_SUCCESS) {
        logger.error("Failed to create renderPass");
    }
}

void VulkanManager::createCommandPool() {
    VkCommandPoolCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    createInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    createInfo.queueFamilyIndex = context.queueFamilyIndices.graphicsFamily;

    if (vkCreateCommandPool(context.device, &createInfo, NULL, &context.commandPool) != VK_SUCCESS) {
        logger.error("Failed to create command pool");
    }
}

void VulkanManager::createCommandBuffers() {
    context.commandBuffers = std::vector<VkCommandBuffer>(MAX_FRAMES_IN_FLIGHT);
    VkCommandBufferAllocateInfo allocInfo = {};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandBufferCount = MAX_FRAMES_IN_FLIGHT;
    allocInfo.commandPool = context.commandPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    if (vkAllocateCommandBuffers(context.device, &allocInfo, context.commandBuffers.data()) != VK_SUCCESS) {
        logger.error("Failed to allocate command buffer");
    }
}

void VulkanManager::createColorResources() {
    createImage(context, context.swapchainImageExtent.width, context.swapchainImageExtent.height, context.swapchainImageFormat, 1, context.msaaSamples, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &context.colorImage, &context.colorImageMemory);
    createImageView(context, &context.colorImageView, context.colorImage, context.swapchainImageFormat, 1, VK_IMAGE_ASPECT_COLOR_BIT);
}

void VulkanManager::createDepthResources() {
    createImage(context, context.swapchainImageExtent.width, context.swapchainImageExtent.height, context.depthFormat, 1, context.msaaSamples, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &context.depthImage, &context.depthImageMemory);
    createImageView(context, &context.depthImageView, context.depthImage, context.depthFormat, 1, VK_IMAGE_ASPECT_DEPTH_BIT);
    transitionImageLayout(context, context.depthImage, context.depthFormat, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
}

void VulkanManager::createFramebuffers() {
    context.framebuffers = std::vector<VkFramebuffer>(context.swapchainImages.size());
    for (uint32_t i = 0; i < context.swapchainImages.size(); i++) {
        VkImageView attachments[] = {context.colorImageView, context.depthImageView, context.swapchainImageViews[i]};
        VkFramebufferCreateInfo createInfo = {};
        createInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        createInfo.renderPass = context.renderPass;
        createInfo.attachmentCount = sizeof(attachments) / sizeof(attachments[0]);
        createInfo.pAttachments = attachments;
        createInfo.width = context.swapchainImageExtent.width;
        createInfo.height = context.swapchainImageExtent.height;
        createInfo.layers = 1;

        if (vkCreateFramebuffer(context.device, &createInfo, NULL, &context.framebuffers[i]) != VK_SUCCESS) {
            logger.error("Failed to create framebuffer");
        }
    }
}

void VulkanManager::createSyncObjects() {
    context.imageAvailableSemaphores = std::vector<VkSemaphore>(MAX_FRAMES_IN_FLIGHT);
    context.renderFinishedSemaphores = std::vector<VkSemaphore>(context.swapchainImageViews.size());
    context.inFlightFences = std::vector<VkFence>(MAX_FRAMES_IN_FLIGHT);

    VkSemaphoreCreateInfo semaphoreCreateInfo = {};
    semaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fenceCreateInfo = {};
    fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        if (vkCreateSemaphore(context.device, &semaphoreCreateInfo, NULL, &context.imageAvailableSemaphores[i]) != VK_SUCCESS ||
            vkCreateFence(context.device, &fenceCreateInfo, NULL, &context.inFlightFences[i]) != VK_SUCCESS) {
            logger.error("Failed to create sync objects");
        }
    }

    for (int i = 0; i < context.swapchainImageViews.size(); i++) {
        if (vkCreateSemaphore(context.device, &semaphoreCreateInfo, NULL, &context.renderFinishedSemaphores[i])) {
            logger.error("Failed to create sync objects");
        }
    }
}

void VulkanManager::createDescriptorPool() {
    VkDescriptorPoolSize poolSizes[3];
    poolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    poolSizes[0].descriptorCount = 256;
    poolSizes[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSizes[1].descriptorCount = 1024;
    poolSizes[2].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    poolSizes[2].descriptorCount = 256;

    VkDescriptorPoolCreateInfo descriptorPoolCreateInfo = {};
    descriptorPoolCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    descriptorPoolCreateInfo.poolSizeCount = sizeof(poolSizes) / sizeof(poolSizes[0]);
    descriptorPoolCreateInfo.pPoolSizes = poolSizes;
    descriptorPoolCreateInfo.maxSets = 1024;
    if (vkCreateDescriptorPool(context.device, &descriptorPoolCreateInfo, NULL, &context.descriptorPool) != VK_SUCCESS) {
        logger.error("Failed to create descriptor pool");
    }
}

void VulkanManager::recreateSwapchain() {
    vkDeviceWaitIdle(context.device);

    // Clean up swapchain and its related resources.
    vkDestroyImageView(context.device, context.colorImageView, NULL);
    vkDestroyImage(context.device, context.colorImage, NULL);
    vkFreeMemory(context.device, context.colorImageMemory, NULL);
    vkDestroyImageView(context.device, context.depthImageView, NULL);
    vkDestroyImage(context.device, context.depthImage, NULL);
    vkFreeMemory(context.device, context.depthImageMemory, NULL);
    for (const auto framebuffer : context.framebuffers) {
        vkDestroyFramebuffer(context.device, framebuffer, nullptr);
    }
    swapchain.cleanup();

    // Recreate.
    swapchain.create();
    createColorResources();
    createDepthResources();
    createFramebuffers();
}

void MaterialGPUAsset::upload(VulkanContext& context, Material& material, GraphicsPipeline& graphicsPipeline, const std::unordered_map<TextureId, TextureGPUAsset>& textureGpuAssetMap) {
    _pipelineLayout = graphicsPipeline.getPipelineLayout();
    VkDescriptorSetLayout setLayout = graphicsPipeline.getDescriptorSetLayout(1);

    VkDescriptorSetAllocateInfo allocInfo = {};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = context.descriptorPool;
    allocInfo.pSetLayouts = &setLayout;
    allocInfo.descriptorSetCount = 1;

    VkResult f = vkAllocateDescriptorSets(context.device, &allocInfo, &_descriptorSet);
    if (f != VK_SUCCESS) {
        logger.error("Failed to allocate material descriptor sets, err = %d", f);
    }

    auto& tgaBaseColor = textureGpuAssetMap.at(material.baseColor->id);

    VkDescriptorImageInfo baseColorImageInfo = {};
    baseColorImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    baseColorImageInfo.imageView = tgaBaseColor.imageView();
    baseColorImageInfo.sampler = context.textureSampler;

    std::vector<VkWriteDescriptorSet> writeDescriptors(1);
    writeDescriptors[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writeDescriptors[0].descriptorCount = 1;
    writeDescriptors[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    writeDescriptors[0].dstSet = _descriptorSet;
    writeDescriptors[0].pImageInfo = &baseColorImageInfo;
    writeDescriptors[0].dstBinding = 0;
    writeDescriptors[0].dstArrayElement = 0;

    vkUpdateDescriptorSets(context.device, writeDescriptors.size(), writeDescriptors.data(), 0, NULL);
}
void MaterialGPUAsset::bind(VkCommandBuffer commandBuffer, MaterialGPUAsset **currMGA) {
    if (*currMGA != this) {
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, _pipelineLayout, 1, 1, &_descriptorSet, 0, NULL);
        *currMGA = this;
    }
}

void MeshGPUAsset::upload(VulkanContext &context, std::vector<Vertex> &vertices, std::vector<uint32_t> indices) {
    createVertexBuffer(context, vertices, &_vertices.buffer, &_vertices.memory);
    createIndexBuffer(context, indices, &_indices.buffer, &_indices.memory);
}
void MeshGPUAsset::bind(VkCommandBuffer commandBuffer, MeshGPUAsset **currMGA) {
    if (*currMGA != this) {
        VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(commandBuffer, 0, 1, &_vertices.buffer, offsets);
        vkCmdBindIndexBuffer(commandBuffer, _indices.buffer, 0, VK_INDEX_TYPE_UINT32);
        *currMGA = this;
    }
}
void TextureGPUAsset::upload(VulkanContext &context, Texture &texture) {
    _texture.mipLevels = std::floor(std::log2(std::max(texture.width, texture.height))) + 1;
    createTextureImage(context, texture.data, texture.width, texture.height, _texture.mipLevels, &_texture.image, &_texture.imageView, &_texture.memory);
}
VkImageView TextureGPUAsset::imageView() const noexcept {
    return _texture.imageView;
}
