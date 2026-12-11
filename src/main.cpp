#include "platform/platform.hpp"
#include "renderer/renderer.hpp"

int main() {
    Platform platform{"REngine", 0, 0, 600, 600};
    Renderer renderer{platform};

    renderer.setTargetFPS(60);
    renderer.start();

    while (!platform.windowClosed) {
        platform.pullEvent();
        std::this_thread::sleep_for(std::chrono::milliseconds((int)(1.0 / 60 * 1000)));
    }

    renderer.joinRendererThread();

    return 0;
}