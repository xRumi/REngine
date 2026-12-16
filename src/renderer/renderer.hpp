#pragma once

#include "platform/platform.hpp"
#include "vulkan/VulkanManager.hpp"
#include <thread>

class Renderer {
public:
    Renderer(Platform& platform) : platform{platform}, vulkanManager{platform} {};
    ~Renderer() = default;
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void start();
    void joinRendererThread();
    void waitForRendererReady();
    void setTargetFPS(int fps);
    void setActiveScene(Scene& scene);

private:
    VulkanManager vulkanManager;
    Platform& platform;

    std::thread rendererThread;
};