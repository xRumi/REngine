#include "ShaderManager.hpp"
#include <fstream>
#include <filesystem>
#include <core/logger.hpp>

ShaderManager::ShaderManager(VulkanContext& context, const std::string& path) : context(context), path(path) {
    if (!std::filesystem::exists(path) || !std::filesystem::is_directory(path)) {
        logger.error("ShaderManager path must be a folder");
    }
}

void ShaderManager::createShaderModules() {
    if (!context.device) {
        logger.error("createShaderModules: device is not initialized");
    }
    for (const auto& entry : std::filesystem::directory_iterator(path)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".spv") continue;

        std::vector<char> shaderCode = readFile(entry.path());

        VkShaderModule module = {};
        VkShaderModuleCreateInfo createInfo = {};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = shaderCode.size();
        createInfo.pCode = (const uint32_t*)shaderCode.data();
        if (vkCreateShaderModule(context.device, &createInfo, NULL, &module) != VK_SUCCESS) {
            logger.error("Failed to create shader module");
        }
        shaderModules.try_emplace(entry.path().filename(), context.device, module);
    }
}

ShaderModule& ShaderManager::getShaderModule(const std::string& name) {
    if (!shaderModules.count(name)) {
        logger.error("ShaderModule '%s' not found", name.c_str());
    }
    return shaderModules.at(name);
}

std::vector<char> ShaderManager::readFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        logger.error("Failed to read '%s' file", path.c_str());
    }

    std::streamsize size = file.tellg();

    if (size <= 0) return {};
    std::vector<char> buf(size);

    file.seekg(0, std::ios::beg);
    file.read(buf.data(), size);
    return buf;
}