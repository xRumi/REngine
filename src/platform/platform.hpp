#pragma once

#include <atomic>
#include <string>
#include "glm/glm.hpp"

#define VK_USE_PLATFORM_WAYLAND_KHR
#include <vulkan/vulkan.h>
#include "GLFW/glfw3.h"

class Platform {
public:
    Platform(const std::string& title, int x, int y, int width, int height);
    ~Platform();
    Platform(const Platform&) = delete;
    Platform& operator=(const Platform&) = delete;

    GLFWwindow* window;

    std::atomic<int> width;
    std::atomic<int> height;
    std::atomic<bool> windowClosed;
    std::atomic<bool> windowResizable;
    std::atomic<bool> windowResized;

    glm::vec2 lastPointerPos;
    glm::vec2 currPointerPos;

    void pullEvent();
private:
};