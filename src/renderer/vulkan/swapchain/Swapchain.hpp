#pragma once

#include "renderer/vulkan/VulkanContext.hpp"

class Swapchain {
public:
    Swapchain(VulkanContext& context) : context(context) {}
    ~Swapchain() { cleanup(); }

    void create();
    void cleanup();
private:
    VulkanContext& context;
};