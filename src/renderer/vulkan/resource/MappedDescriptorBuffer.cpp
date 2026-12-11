#include "MappedDescriptorBuffer.hpp"
#include "core/logger.hpp"

void MappedDescriptorBuffer::create(VkDescriptorSetLayout layout, uint64_t binding, VkDescriptorType descriptorType, VkDeviceSize size, int count) {
    descriptorSets.resize(count);
    buffers.resize(count);
    memories.resize(count);
    maps.resize(count);

    for (int i = 0; i < count; i++) {
        createBuffer(context, size, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &buffers[i], &memories[i]);
        vkMapMemory(context.device, memories[i], 0, size, 0, &maps[i]);
    }

    std::vector<VkDescriptorSetLayout> layouts(count, layout);

    VkDescriptorSetAllocateInfo allocInfo = {};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = context.descriptorPool;
    allocInfo.pSetLayouts = layouts.data();
    allocInfo.descriptorSetCount = layouts.size();
    if (vkAllocateDescriptorSets(context.device, &allocInfo, descriptorSets.data()) != VK_SUCCESS) {
        logger.error("Failed to allocate descriptor sets");
    }

    for (size_t i = 0; i < count; i++) {
        std::vector<VkWriteDescriptorSet> writeDescriptors(1);

        VkDescriptorBufferInfo descriptorBufferInfo = {};
        descriptorBufferInfo.buffer = buffers[i];
        descriptorBufferInfo.offset = 0;
        descriptorBufferInfo.range = size;

        writeDescriptors[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writeDescriptors[0].descriptorType = descriptorType;
        writeDescriptors[0].descriptorCount = 1;
        writeDescriptors[0].dstSet = descriptorSets[i];
        writeDescriptors[0].pBufferInfo = &descriptorBufferInfo;
        writeDescriptors[0].dstBinding = binding;
        writeDescriptors[0].dstArrayElement = 0;

        vkUpdateDescriptorSets(context.device, writeDescriptors.size(), writeDescriptors.data(), 0, NULL);
    }
}

void *MappedDescriptorBuffer::get(int index) { return maps.at(index); }
VkDescriptorSet* MappedDescriptorBuffer::getDescriptorSet(int index) {
    return &descriptorSets.at(index);
}