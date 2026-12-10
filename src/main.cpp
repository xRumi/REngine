#include "platform/platform.hpp"
#include "renderer/renderer.hpp"

int main() {
    Platform platform{"REngine", 0, 0, 600, 600};
    Renderer renderer{platform};

    renderer.setTargetFPS(60);
    renderer.start();

    while (!platform.windowClosed) {
        platform.pullEvent();
    }

    renderer.joinRendererThread();

    return 0;
}