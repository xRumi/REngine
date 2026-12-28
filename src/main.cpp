#include "platform/platform.hpp"
#include "renderer/renderer.hpp"
#include "resource/Model.hpp"
#include "resource/World.hpp"
#include "tracy/Tracy.hpp"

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
    Model& testModel = world.loadModelFromGLTF("assets/world/models/BoxAnimated/BoxAnimated.gltf");

    // Create scene and add entity.
    Scene& mainScene = world.createScene("mainScene");
    auto& testEntity = mainScene.createEntity<ModelEntity>("testModel", testModel);

    testEntity.translation.z = -10;

    // Set active scene.
    world.setActiveScene(mainScene.id());

    // KeyPressHandler for keypress
    KeyPressHandler xKey;

    // Tracy
    tracy::SetThreadName("Main Thread");

    // Main loop.
    float targetFrameTime = 1.0 / 60;
    auto lastFrameTime = std::chrono::steady_clock::now();
    while (!platform.windowClosed) {
        auto currFrameTime = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(currFrameTime - lastFrameTime).count();

        {
            ZoneScopedN("MainLoop");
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
            // testEntity.rotation = glm::normalize(testEntity.rotation * r);

            // Tick.
            world.tick(dt);
        }

        {
            ZoneScopedN("MainLoop_sleep")
            // Sleep if finished early.
            std::chrono::duration<float> frameTime = std::chrono::steady_clock::now() - currFrameTime;
            if (frameTime.count() < targetFrameTime) {
                std::this_thread::sleep_for(std::chrono::duration<float>(targetFrameTime - frameTime.count()));
            }
        }

        lastFrameTime = currFrameTime;
        FrameMark;
    }

    // Wait for renderer thread to finish.
    renderer.joinRendererThread();

    return 0;
}