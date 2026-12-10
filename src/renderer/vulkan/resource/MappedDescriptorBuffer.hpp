#pragma once

#include "renderer/vulkan/VulkanContext.hpp"

class MappedDescriptorBuffer {
public:

    MappedDescriptorBuffer(VulkanContext& context) : context(context) {}
    ~MappedDescriptorBuffer() = default;

    void create(VkDescriptorSetLayout layout, uint64_t binding, VkDescriptorType descriptorType, VkDeviceSize size, int count);

    std::vector<VkDescriptorSet> descriptorSets;
    std::vector<VkBuffer> buffers;
    std::vector<VkDeviceMemory> memories;
    std::vector<void*> maps;

private:
    VulkanContext& context;
};