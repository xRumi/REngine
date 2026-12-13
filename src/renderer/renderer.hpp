#pragma once

#include "platform/platform.hpp"
#include "vulkan/VulkanManager.hpp"
#include <thread>

class Renderer {
public:
    Renderer(Platform& platform);
    ~Renderer() = default;
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void start();
    void joinRendererThread();
    void setTargetFPS(int fps);
    void setCamera(Camera camera);

private:
    VulkanManager vulkanManager;
    Platform& platform;

    std::thread rendererThread;
};