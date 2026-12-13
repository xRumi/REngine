#include "renderer.hpp"
#include <chrono>

Renderer::Renderer(Platform& platform) : platform{platform}, vulkanManager{platform} {
}

void Renderer::start() {
    rendererThread = std::thread(&VulkanManager::run, &vulkanManager);
}

void Renderer::joinRendererThread() {
    if (!rendererThread.joinable()) return;
    rendererThread.join();
}
void Renderer::setTargetFPS(int fps) {
    vulkanManager.setTargetFrameTime(1.0 / fps);
}
void Renderer::setCamera(Camera camera) {
    vulkanManager.setCamera(camera);
}