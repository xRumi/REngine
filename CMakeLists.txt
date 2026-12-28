cmake_minimum_required(VERSION 3.16)
project(REngine VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_program(MAKE_EXE NAMES make)

find_package(Vulkan REQUIRED)
include(FetchContent)

# Get GLFW
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE
    SYSTEM
)
set(GLFW_BUILD_DOCS OFF)
set(GLFW_BUILD_TESTS OFF)
set(GLFW_BUILD_EXAMPLES OFF)
FetchContent_MakeAvailable(glfw)

# Get GLM
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.3
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE
    SYSTEM
)
set(GLM_BUILD_TESTS OFF)
FetchContent_MakeAvailable(glm)

# Get STB
FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE
    SYSTEM
)
FetchContent_MakeAvailable(stb)
add_library(stb_image INTERFACE)
target_include_directories(stb_image INTERFACE ${stb_SOURCE_DIR})

# Get fastgltf
FetchContent_Declare(
    fastgltf
    GIT_REPOSITORY https://github.com/spnda/fastgltf.git
    GIT_TAG        v1.0.2
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE
    SYSTEM
)
FetchContent_MakeAvailable(fastgltf)

# Get Tracy
FetchContent_Declare(
    tracy
    GIT_REPOSITORY https://github.com/wolfpld/tracy.git
    GIT_TAG        v0.15.1
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE
    SYSTEM
)
set(TRACY_ENABLE ON)
set(TRACY_ON_DEMAND ON)
# Tracy GUI becomes unresponsive around std::this_thread::sleep_for or sleep.
# No system tracing helps.
set(TRACY_NO_SYSTEM_TRACING ON)
FetchContent_MakeAvailable(tracy)

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/platform/glfw/glfw.cpp
    src/renderer/renderer.cpp
    src/renderer/vulkan/VulkanManager.cpp
    src/renderer/vulkan/shader/ShaderManager.cpp
    src/renderer/vulkan/pipeline/PipelineManager.cpp
    src/renderer/vulkan/pipeline/GraphicsPipeline.cpp
    src/renderer/vulkan/pipeline/GraphicsPipelineDescription.cpp
    src/renderer/vulkan/swapchain/Swapchain.cpp
    src/renderer/vulkan/resource/common.cpp
    src/renderer/vulkan/resource/MappedDescriptorBuffer.cpp
    src/resource/Model.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE include src)
target_link_libraries(${PROJECT_NAME}
    PRIVATE Vulkan::Vulkan
            glfw
            glm
            stb_image
            fastgltf
            Tracy::TracyClient
)

# Compile shaders
add_custom_target(CompileShaders ALL
    COMMAND ${MAKE_EXE} -C "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders"
    COMMENT "Building SPIR-V shaders"
    VERBATIM
)

add_dependencies(${PROJECT_NAME} CompileShaders)