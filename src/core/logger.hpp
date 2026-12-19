#pragma once

#include "glm/ext/vector_float3.hpp"
#include "glm/ext/vector_float4.hpp"
#include "glm/ext/quaternion_float.hpp"
#include <iomanip>
#include <iostream>
#include <mutex>
#include <string>

#define ANSI_RESET_ALL          "\x1b[0m"

#define ANSI_COLOR_BLACK        "\x1b[30m"
#define ANSI_COLOR_RED          "\x1b[31m"
#define ANSI_COLOR_GREEN        "\x1b[32m"
#define ANSI_COLOR_YELLOW       "\x1b[33m"
#define ANSI_COLOR_BLUE         "\x1b[34m"
#define ANSI_COLOR_MAGENTA      "\x1b[35m"
#define ANSI_COLOR_CYAN         "\x1b[36m"
#define ANSI_COLOR_WHITE        "\x1b[37m"

#define ANSI_BACKGROUND_BLACK   "\x1b[40m"
#define ANSI_BACKGROUND_RED     "\x1b[41m"
#define ANSI_BACKGROUND_GREEN   "\x1b[42m"
#define ANSI_BACKGROUND_YELLOW  "\x1b[43m"
#define ANSI_BACKGROUND_BLUE    "\x1b[44m"
#define ANSI_BACKGROUND_MAGENTA "\x1b[45m"
#define ANSI_BACKGROUND_CYAN    "\x1b[46m"
#define ANSI_BACKGROUND_WHITE   "\x1b[47m"

#define ANSI_STYLE_BOLD         "\x1b[1m"
#define ANSI_STYLE_ITALIC       "\x1b[3m"
#define ANSI_STYLE_UNDERLINE    "\x1b[4m"

enum class LogLevel { FATAL, ERROR, WARN, INFO, DEBUG, TRACE, TEST };

static std::mutex loggerMtx;

class Logger {
public:
    Logger(){}
    Logger(const std::string& prefix) : prefix(prefix + " | ") {}
    ~Logger(){}

    // Logs the fatal error and exits with status -1
    template<typename... Args>
    void fatal(const char* format, Args... args) {
        log(LogLevel::FATAL, format, args...);
        std::exit(-1);
    }

    // Logs the error and exits with status -1
    template<typename... Args>
    void error(const char* format, Args... args) {
        log(LogLevel::ERROR, format, args...);
        std::exit(-1);
    }

    template<typename... Args>
    void warn(const char* format, Args... args) {
        log(LogLevel::WARN, format, args...);
    }

    template<typename... Args>
    void info(const char* format, Args... args) {
        log(LogLevel::INFO, format, args...);
    }

    template<typename... Args>
    void debug(const char* format, Args... args) {
        log(LogLevel::DEBUG, format, args...);
    }

    template<typename... Args>
    void trace(const char* format, Args... args) {
        log(LogLevel::TRACE, format, args...);
    }

    template<typename... Args>
    void test(const char* format, Args... args) {
        log(LogLevel::TEST, format, args...);
    }

    void debugVec3(const glm::vec3& v) {
        debug("%.2f, %.2f, %.2f", v.x, v.y, v.z);
    }

    void debugVec4(const glm::vec4& v) {
        debug("%.2f, %.2f, %.2f, %.2f", v.x, v.y, v.z, v.w);
    }

    void debugQuat(const glm::quat& v) {
        debug("%.2f, %.2f, %.2f, %.2f", v.x, v.y, v.z, v.w);
    }

    void setPrefix(const std::string& val) { prefix = val; }

private:
    std::string prefix;

    template<typename... Args>
    void log(LogLevel level, const char* format, Args... args) {
        #pragma clang diagnostic push
        #pragma clang diagnostic ignored "-Wformat-security"

        int size = std::snprintf(nullptr, 0, format, args...) + 1;
        if (size <= 0) return;

        std::vector<char> buf(size);
        std::snprintf(buf.data(), size, format, args...);

        #pragma clang diagnostic pop

        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());

        std::ostringstream entry;
        entry << std::put_time(std::localtime(&now), "%I:%M:%S %p") << levelToString(level) << prefix << buf.data() << ANSI_RESET_ALL << '\n';

        std::lock_guard<std::mutex> lock(loggerMtx);
        std::cout << entry.str();
    }

    std::string levelToString(LogLevel level) {
        switch (level) {
            case LogLevel::FATAL: return ANSI_COLOR_RED ANSI_STYLE_BOLD     " [ FATAL ] ";
            case LogLevel::ERROR: return ANSI_COLOR_RED ANSI_STYLE_BOLD     " [ ERROR ] ";
            case LogLevel::WARN:  return ANSI_COLOR_RED ANSI_STYLE_BOLD     " [ WARN  ] ";
            case LogLevel::INFO:  return ANSI_COLOR_GREEN ANSI_STYLE_BOLD   " [ INFO  ] " ANSI_RESET_ALL;
            case LogLevel::DEBUG: return ANSI_COLOR_MAGENTA ANSI_STYLE_BOLD " [ DEBUG ] " ANSI_RESET_ALL;
            case LogLevel::TRACE: return ANSI_COLOR_BLUE ANSI_STYLE_BOLD    " [ TRACE ] " ANSI_RESET_ALL;
            case LogLevel::TEST:  return ANSI_COLOR_CYAN ANSI_STYLE_BOLD    " [ TEST  ] " ANSI_RESET_ALL;
            default:              return "UNKWN";
        }
    }
};

// Default logger.
static Logger logger;