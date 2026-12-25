#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructureAllocator.h"

VulkanAccelKHRResource
VulkanAccelerationStructureAllocator::createAccelerationStructureResource(VkDevice device,
    VulkanResourceAllocator *resourceAllocator,
    const VkAccelerationStructureCreateInfoKHR &createInfo)
{
    VulkanAccelKHRResource result;
    result.buffer = resourceAllocator->createBuffer(createInfo.size,
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR |
            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);

    VkAccelerationStructureCreateInfoKHR vkCreateInfo = createInfo;
    vkCreateInfo.buffer = result.buffer.buffer;
    vkCreateAccelerationStructureKHR(
        device, &vkCreateInfo, nullptr, &result.accel);

    if ((void *)vkGetAccelerationStructureDeviceAddressKHR != nullptr) {
        VkAccelerationStructureDeviceAddressInfoKHR info{
            VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
        info.accelerationStructure = result.accel;
        result.address = vkGetAccelerationStructureDeviceAddressKHR(device, &info);
    }
    return result;
}

void
VulkanAccelerationStructureAllocator::destroyAccelerationStructureResource(VkDevice device,
    VulkanResourceAllocator *resourceAllocator, VulkanAccelKHRResource &accelerationStructure)
{
    vkDestroyAccelerationStructureKHR(device, accelerationStructure.accel, nullptr);
    resourceAllocator->destroy(accelerationStructure.buffer);
    accelerationStructure = VulkanAccelKHRResource();
}
