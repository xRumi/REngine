#include "platform/platform.hpp"
#include "renderer/renderer.hpp"
#include "resource/Model.hpp"
#include "resource/World.hpp"

int main() {
    Platform platform{"REngine", 0, 0, 600, 600};
    Renderer renderer{platform};

    // Set FPS and start renderer.
    renderer.setTargetFPS(144);
    renderer.start();
    renderer.waitForRendererReady();

    // Lock mouse pointer to the window.
    platform.lockPointer();

    World world{renderer};

    // Load models and store them in world.
    Model& boxModel = world.loadModelFromGLTF("assets/world/models/CesiumMilkTruck/CesiumMilkTruck.gltf");

    // Create scene and add entity.
    Scene& mainScene = world.createScene("mainScene");
    auto& box = mainScene.createEntity<ModelEntity>("box", boxModel);

    box.translation.z = -10;

    // Set active scene.
    world.setActiveScene(mainScene.id());

    // KeyPressHandler for keypress
    KeyPressHandler xKey;

    // Main loop.
    float targetFrameTime = 1.0 / 60;
    auto lastFrameTime = std::chrono::steady_clock::now();
    while (!platform.windowClosed) {
        auto currFrameTime = std::chrono::steady_clock::now();
        double dt = std::chrono::duration<double>(currFrameTime - lastFrameTime).count();

        // Handle input.
        platform.pullEvent();
        if (platform.isKeyDown(GLFW_KEY_ESCAPE)) platform.windowClosed = true;
        if (xKey(platform.isKeyDown(GLFW_KEY_X))) {
            SceneSettings settings = mainScene.settings();
            settings.wireframe ^= true;
            mainScene.setSettings(settings);
        }
        mainScene.cameraHandler.updateFromPlatformInput(platform, dt);

        // Rotate box.
        glm::quat r = glm::angleAxis(glm::radians(90.0f) * (float)dt, glm::vec3(1.0f, 1.0f, 1.0f));
        // box.rotation = glm::normalize(box.rotation * r);

        // Tick.
        world.tick(dt);

        // Sleep if finished early.
        std::chrono::duration<double> frameTime = std::chrono::steady_clock::now() - currFrameTime;
        if (frameTime.count() < targetFrameTime) {
            std::this_thread::sleep_for(std::chrono::duration<double>(targetFrameTime - frameTime.count()));
        }
        lastFrameTime = currFrameTime;
    }

    // Wait for renderer thread to finish.
    renderer.joinRendererThread();

    return 0;
}