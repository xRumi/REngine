#include "renderer.hpp"

void Renderer::start() {
    rendererThread = std::thread(&VulkanManager::run, &vulkanManager);
}

void Renderer::joinRendererThread() {
    if (!rendererThread.joinable()) return;
    rendererThread.join();
}
void Renderer::waitForRendererReady() {
    vulkanManager.ready.wait(false);
}
void Renderer::setTargetFPS(int fps) {
    vulkanManager.setTargetFrameTime(1.0 / fps);
}
void Renderer::setActiveScene(Scene& scene) {
    vulkanManager.setActiveScene(scene);
}