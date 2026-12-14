#include "platform/platform.hpp"
#include "renderer/renderer.hpp"
#include "core/logger.hpp"
#include "resource/Model.hpp"

void logVec3(glm::vec3 v) {
    logger.debug("%.2f, %.2f, %.2f", v.x, v.y, v.z);
}

void handleCamera(Camera& camera, Platform& platform, double deltaTime) {
    if (platform.isWindowFocused() && platform.isPointerLocked()) {
        glm::vec3 rotation = camera.rotation;
        glm::vec2 pointerRelative = platform.getPointerRelativePos();

        float mouseSensitivity = 1.f;

        rotation.x += -pointerRelative.x / platform.width * mouseSensitivity;
        rotation.y += -pointerRelative.y / platform.height * mouseSensitivity;
        rotation.x = fmodf(rotation.x, glm::radians(360.f));
        rotation.y = glm::clamp(rotation.y, -1.5f, 1.5f);
        camera.rotation = rotation;

        camera.front.x = -glm::sin(camera.rotation.x) * glm::cos(camera.rotation.y);
        camera.front.y = glm::sin(camera.rotation.y);
        camera.front.z = -glm::cos(camera.rotation.x) * glm::cos(camera.rotation.y);
        camera.front = glm::normalize(camera.front);
    }

    glm::vec3 position = camera.position;
    glm::vec3 worldUp(0.f, 1.f, 0.f);
    glm::vec3 front = camera.front;
    glm::vec3 right = glm::normalize(glm::cross(front, worldUp));
    glm::vec3 up = glm::normalize(glm::cross(right, front));

    float moveSpeed = 10 * deltaTime;

    if (platform.isKeyDown('W')) position += front * moveSpeed;
    if (platform.isKeyDown('S')) position -= front * moveSpeed;
    if (platform.isKeyDown('A')) position -= right * moveSpeed;
    if (platform.isKeyDown('D')) position += right * moveSpeed;
    if (platform.isKeyDown('Q')) position += up * moveSpeed;
    if (platform.isKeyDown('E')) position -= up * moveSpeed;

    camera.position = position;
}

int main() {
    Platform platform{"REngine", 0, 0, 600, 600};
    Renderer renderer{platform};
    Camera camera;

    renderer.setTargetFPS(144);
    renderer.start();
    renderer.waitForRendererReady();

    platform.lockPointer();

    fastgltf::Parser parser;

    Model suzanne{};
    suzanne.loadFromGLTF(parser, "assets/world/models/Suzanne/test.gltf");

    float targetFrameTime = 1.0 / 60;
    auto lastFrameTime = std::chrono::steady_clock::now();
    while (!platform.windowClosed) {
        auto currFrameTime = std::chrono::steady_clock::now();
        std::chrono::duration<double> deltaTime = currFrameTime - lastFrameTime;
        platform.pullEvent();

        if (platform.isKeyDown(GLFW_KEY_ESCAPE)) platform.windowClosed = true;

        handleCamera(camera, platform, deltaTime.count());
        renderer.setCamera(camera);

        std::chrono::duration<double> frameTime = std::chrono::steady_clock::now() - currFrameTime;
        if (frameTime.count() < targetFrameTime) {
            std::this_thread::sleep_for(std::chrono::duration<double>(targetFrameTime - frameTime.count()));
        }

        lastFrameTime = currFrameTime;
    }

    renderer.joinRendererThread();

    return 0;
}