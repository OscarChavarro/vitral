#ifndef __VULKAN_BUFFERS__
#define __VULKAN_BUFFERS__

#include <cstdio>
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

class VulkanBuffers {
  public:

    static VkBufferCreateInfo
    makeBufferCreateInfo(
        VkDeviceSize size, VkBufferUsageFlags usage, VkBufferCreateFlags flags = 0)
    {
        VkBufferCreateInfo createInfo = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        createInfo.size = size;
        createInfo.usage = usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        createInfo.flags = flags;

        return createInfo;
    }

    static VkBufferViewCreateInfo
    makeBufferViewCreateInfo(VkBuffer buffer, VkFormat format, VkDeviceSize range,
        VkDeviceSize offset = 0, VkBufferViewCreateFlags flags = 0)
    {
        VkBufferViewCreateInfo createInfo = {
            VK_STRUCTURE_TYPE_BUFFER_VIEW_CREATE_INFO};
        createInfo.buffer = buffer;
        createInfo.offset = offset;
        createInfo.range = range;
        createInfo.flags = flags;
        createInfo.format = format;

        return createInfo;
    }

    static VkBufferViewCreateInfo
    makeBufferViewCreateInfo(const VkDescriptorBufferInfo &descrInfo, VkFormat fmt,
        VkBufferViewCreateFlags flags = 0)
    {
        VkBufferViewCreateInfo createInfo = {
            VK_STRUCTURE_TYPE_BUFFER_VIEW_CREATE_INFO};
        createInfo.buffer = descrInfo.buffer;
        createInfo.offset = descrInfo.offset;
        createInfo.range = descrInfo.range;
        createInfo.flags = flags;
        createInfo.format = fmt;

        return createInfo;
    }

    static VkDeviceAddress
    getBufferDeviceAddress(VkDevice device, VkBuffer buffer)
    {
        if (buffer == VK_NULL_HANDLE)
            return 0ULL;

        VkBufferDeviceAddressInfo info = {
            VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
        info.buffer = buffer;
        return vkGetBufferDeviceAddress(device, &info);
    }

    static VkBuffer
    createBuffer(VkDevice device, VkBufferCreateInfo info)
    {
        VkBuffer buffer;
        VkResult result = vkCreateBuffer(device, &info, nullptr, &buffer);
        if (!(result == VK_SUCCESS)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        return buffer;
    }

    static VkBufferView
    createBufferView(VkDevice device, VkBufferViewCreateInfo info)
    {
        VkBufferView bufferView;
        VkResult result = vkCreateBufferView(device, &info, nullptr, &bufferView);
        if (!(result == VK_SUCCESS)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        return bufferView;
    }

};

#endif
