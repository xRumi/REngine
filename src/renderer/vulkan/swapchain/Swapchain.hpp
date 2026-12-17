#pragma once

#include "core/logger.hpp"
#include "renderer/vulkan/VulkanContext.hpp"

class Swapchain {
public:
    Swapchain(VulkanContext& context) : context(context) {}
    ~Swapchain() { cleanup(); }

    void create();
    void cleanup();
private:
    Logger logger{"Swapchain"};

    VulkanContext& context;
};