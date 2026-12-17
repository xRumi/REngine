#pragma once

#include "glm/ext/matrix_float4x4.hpp"
#include "glm/ext/vector_float2.hpp"
#include "glm/ext/vector_float3.hpp"
#include "glm/ext/vector_float4.hpp"
#include <atomic>
#include <chrono>

struct Vertex {
    glm::vec3 position{};
    glm::vec4 color{1.0f, 1.0f, 1.0f, 1.0f};
    glm::vec2 texCoord{};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec4 tangent{1.0f, 0.0f, 0.0f, 1.0f};
    glm::vec4 weights{};
    glm::vec4 joints{};
};

struct __attribute__((aligned(16))) FrameUBO {
    glm::mat4 view;
    glm::mat4 projection;
    glm::vec4 cameraPos;
};

struct __attribute__((aligned(16))) LightUBO {
    uint32_t pointLightCount, directionalLightCount;
    float f_reserve[2];
};

struct PushConstant0 {
    glm::mat4 model{1.0f};
    glm::mat4 node{1.0f};
};

struct SSBO_0 {
};

struct SpinLock {
    std::atomic<bool> flag{false};
    void lock() {
        while (true) {
            if (!flag.exchange(true, std::memory_order_acquire)) {
                return;
            }
            while (flag.load(std::memory_order_relaxed));
        }
    }
    bool try_lock() {
        return !flag.load(std::memory_order_relaxed) && !flag.exchange(true, std::memory_order_acquire);
    }
    void unlock() {
        flag.store(false, std::memory_order_release);
    }
};

template<typename T>
class AtomicBufferedType {
public:
    void write(const T& v) {
        t_lock.lock();
        t[writeIndex] = v;
        t_lock.unlock();
    }
    const T read() {
        if (t_lock.try_lock()) {
            t[readIndex] = t[writeIndex];
            t_lock.unlock();
        }
        return t[1];
    }
private:
    T t[2];
    const int writeIndex = 0, readIndex = 1;
    SpinLock t_lock;
};

class PassiveDelay {
public:
    PassiveDelay(int ms) : startTime(std::chrono::steady_clock::now()), duration(ms) {}

    bool isDone() const {
        auto now = std::chrono::steady_clock::now();
        return (now - startTime) >= duration;
    }

    bool isDoneIfSoReset() {
        bool done = isDone();
        if (done) reset();
        return done;
    }

    void reset() {
        startTime = std::chrono::steady_clock::now();
    }
private:
    std::chrono::steady_clock::time_point startTime;
    std::chrono::milliseconds duration;
};

class KeyPressHandler {
public:
    bool operator()(bool pressed) {
        if (prevPress != pressed) {
            prevPress = pressed;
            return pressed;
        }
        return false;
    }
private:
    bool prevPress{false};
};

template<typename T>
T nextId() {
    static T id{1};
    return id++;
}
template<typename T>
constexpr T operator++(T& id, int) noexcept {
    T oldId = id;
    id = static_cast<T>(static_cast<int>(id) + 1);
    return oldId;
}