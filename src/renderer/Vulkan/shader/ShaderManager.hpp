#pragma once

#include <map>
#include <string>
#include <vector>
#include <vulkan/vulkan_core.h>

class ShaderModule {
public:
    ShaderModule(VkDevice device, VkShaderModule module);
    ~ShaderModule();

    VkDevice device;
    VkShaderModule module;
};

class ShaderManager {
public:
    ShaderManager(const std::string& path);
    ~ShaderManager() = default;

    ShaderModule createShaderModule(VkDevice device, const std::string& name);
private:
    std::map<std::string, std::vector<char>> shaderCodes;
    std::vector<char> readFile(const std::string& path);
};