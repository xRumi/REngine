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
    if (glfwWindowShouldClose(window))
        windowClosed = true;
    glfwPollEvents();
}
void Platform::lockPointer() {
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}
void Platform::unlockPointer() {
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
}
void Platform::hidePointer() {
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_CAPTURED);
}
void Platform::unhidePointer() {
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
}
void Platform::setResizeable(bool value) {
    glfwSetWindowAttrib(window, GLFW_RESIZABLE, value ? GLFW_TRUE : GLFW_FALSE);
    windowResizable = value;
}
void Platform::setWindowFullScreen(bool value) {
    glfwSetWindowMonitor(window, value ? glfwGetPrimaryMonitor() : NULL, 0, 0, width, height, GLFW_DONT_CARE);
}
bool Platform::isKeyDown(int key) {
    return glfwGetKey(window, key) == GLFW_PRESS;
}
bool Platform::isPointerLocked() {
    return glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
}
bool Platform::isWindowFocused() {
    return glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE;
}

glm::vec2 Platform::getPointerRelativePos() {
    glm::vec2 ret = currPointerPos - lastPointerPos;
    lastPointerPos = currPointerPos;
    return ret;
}

glm::vec2 Platform::getCurrPointerPos() {
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);
    return glm::vec2(xpos, ypos);
}