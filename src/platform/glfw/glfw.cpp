#include "../platform.hpp"
#include "core/logger.hpp"

Platform::Platform(const std::string& title, int x, int y, int width, int height) {
    if (!glfwInit()) logger.error("Failed to initialize GLFW");

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    if ((window = glfwCreateWindow(width, height, title.c_str(), NULL, NULL)) == NULL) logger.error("Failed to create glfw window");

    this->width = width;
    this->height = height;
    this->isWindowResizable = true;
}

Platform::~Platform() {
    glfwDestroyWindow(window);
    glfwTerminate();
}

void Platform::pullEvent() {
    if (glfwWindowShouldClose(window)) isWindowClosed = true;
    glfwPollEvents();
}