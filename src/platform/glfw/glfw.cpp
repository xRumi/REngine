#include "../platform.hpp"
#include "core/logger.hpp"

void glfw_window_size(GLFWwindow* window, int width, int height) {
    Platform* platform = static_cast<Platform*>(glfwGetWindowUserPointer(window));

    platform->width = width;
    platform->height = height;
    platform->windowResized = true;
}
void glfw_cursor_pos(GLFWwindow* window, double xpos, double ypos) {
    Platform* platform = static_cast<Platform*>(glfwGetWindowUserPointer(window));

    platform->lastPointerPos = platform->currPointerPos;
    platform->currPointerPos = (glm::vec2){xpos, ypos};
}

Platform::Platform(const std::string& title, int x, int y, int width, int height) {
    if (!glfwInit()) logger.error("Failed to initialize GLFW");

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    if ((window = glfwCreateWindow(width, height, title.c_str(), NULL, NULL)) == NULL) logger.error("Failed to create glfw window");

    this->width = width;
    this->height = height;
    this->windowResizable = true;

    glfwSetWindowUserPointer(window, this);

    glfwSetWindowSizeCallback(window, &glfw_window_size);
    glfwSetCursorPosCallback(window, &glfw_cursor_pos);
}

Platform::~Platform() {
    glfwDestroyWindow(window);
    glfwTerminate();
}

void Platform::pullEvent() {
    if (glfwWindowShouldClose(window)) windowClosed = true;
    glfwPollEvents();
}