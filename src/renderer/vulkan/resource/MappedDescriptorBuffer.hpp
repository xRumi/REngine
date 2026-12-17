#pragma once

#include "core/logger.hpp"
#include "renderer/vulkan/VulkanContext.hpp"

class MappedDescriptorBuffer {
public:

    MappedDescriptorBuffer(VulkanContext& context) : context(context) {}
    ~MappedDescriptorBuffer() = default;

    void create(VkDescriptorSetLayout layout, uint64_t binding, VkDescriptorType descriptorType, VkDeviceSize size, int count);
    void* get(int index);
    VkDescriptorSet* getDescriptorSet(int index);

private:
    Logger logger{"MappedDescriptorBuffer"};
    VulkanContext& context;

    std::vector<VkDescriptorSet> descriptorSets;
    std::vector<VkBuffer> buffers;
    std::vector<VkDeviceMemory> memories;
    std::vector<void*> maps;
};