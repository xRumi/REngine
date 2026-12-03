#include "ShaderManager.hpp"
#include <fstream>
#include <filesystem>
#include <core/logger.hpp>

ShaderManager::ShaderManager(const std::string& path) {
    if (!std::filesystem::exists(path) || !std::filesystem::is_directory(path)) {
        logger.error("ShaderManager path must be a folder");
    }

    for (const auto& entry : std::filesystem::directory_iterator(path)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".spv") continue;

        logger.debug("\tFound %s", entry.path().filename().c_str());
        shaderCodes[entry.path().filename()] = readFile(entry.path());
    }
}

ShaderModule ShaderManager::createShaderModule(VkDevice device, const std::string& name) {
    if (!shaderCodes.count(name)) {
        logger.error("Requested for shader '%s' but not found", name.c_str());
    }
    const std::vector<char>& shaderCode = shaderCodes[name];

    VkShaderModule module = {};
    VkShaderModuleCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = shaderCode.size();
    createInfo.pCode = (const uint32_t*)shaderCode.data();
    if (vkCreateShaderModule(device, &createInfo, NULL, &module) != VK_SUCCESS) {
        logger.error("Failed to create shader module");
    }
    return ShaderModule{device, module};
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

ShaderModule::ShaderModule(VkDevice device, VkShaderModule module) : device{device}, module{module} {
}
ShaderModule::~ShaderModule() {
    vkDestroyShaderModule(device, module, nullptr);
}