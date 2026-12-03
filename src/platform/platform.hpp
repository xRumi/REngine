#pragma once

#include <string>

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

    int width;
    int height;
    bool isWindowClosed;
    bool isWindowResizable;

    void pullEvent();
private:

    void glfw_window_size(GLFWwindow* window, int width, int height);
    void glfw_cursor_pos(GLFWwindow* window, double xpos, double ypos);
};