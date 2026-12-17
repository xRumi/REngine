#pragma once

#include "core/logger.hpp"
#include "renderer/vulkan/VulkanContext.hpp"

#include <unordered_map>
#include <string>
#include <vector>
#include <vulkan/vulkan_core.h>

class ShaderModule {
public:
    ShaderModule(VkDevice device, VkShaderModule module) : device{device}, module{module} {};
    ~ShaderModule() {
        vkDestroyShaderModule(device, module, nullptr);
    };

    VkDevice device;
    VkShaderModule module;
};

class ShaderManager {
public:
    ShaderManager(VulkanContext& context, const std::string& path);
    ~ShaderManager() = default;

    void createShaderModules();
    ShaderModule& getShaderModule(const std::string& name);
private:
    Logger logger{"ShaderManager"};
    VulkanContext& context;

    const std::string path;
    std::unordered_map<std::string, ShaderModule> shaderModules;
    std::vector<char> readFile(const std::string& path);
};