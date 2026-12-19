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
    Model& carModel = world.loadModelFromGLTF("assets/world/models/CesiumMilkTruck/CesiumMilkTruck.gltf");

    // Create scene and add entity.
    Scene& mainScene = world.createScene("mainScene");
    auto& car = mainScene.createEntity<ModelEntity>("car", carModel);

    car.translation.z = -10;

    // Set active scene.
    world.setActiveScene(mainScene.id());

    // KeyPressHandler for keypress
    KeyPressHandler xKey;

    // Main loop.
    float targetFrameTime = 1.0 / 60;
    auto lastFrameTime = std::chrono::steady_clock::now();
    while (!platform.windowClosed) {
        auto currFrameTime = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(currFrameTime - lastFrameTime).count();

        // Handle input.
        platform.pullEvent();
        if (platform.isKeyDown(GLFW_KEY_ESCAPE)) platform.windowClosed = true; // Exit.
        if (xKey(platform.isKeyDown(GLFW_KEY_X))) {
            // Toggles wireframe mode.
            SceneSettings settings = mainScene.settings();
            settings.wireframe ^= true;
            mainScene.setSettings(settings);
        }
        // Handle camera.
        mainScene.cameraHandler.updateFromPlatformInput(platform, dt);

        // Rotate entity.
        // glm::quat r = glm::angleAxis(glm::radians(90.0f) * (float)dt, glm::vec3(1.0f, 1.0f, 1.0f));
        // car.rotation = glm::normalize(car.rotation * r);

        // Tick.
        world.tick(dt);

        // Sleep if finished early.
        std::chrono::duration<float> frameTime = std::chrono::steady_clock::now() - currFrameTime;
        if (frameTime.count() < targetFrameTime) {
            std::this_thread::sleep_for(std::chrono::duration<float>(targetFrameTime - frameTime.count()));
        }
        lastFrameTime = currFrameTime;
    }

    // Wait for renderer thread to finish.
    renderer.joinRendererThread();

    return 0;
}