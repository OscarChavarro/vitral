
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocatorDma.h"
#include <cstdio>

#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"
#include "vsdk/toolkit/render/vulkan14/image/VulkanImages.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemAllocatorDma.h"

VulkanResourceAllocatorDma::~VulkanResourceAllocatorDma() { deinit(); }

void
VulkanResourceAllocatorDma::init(VkDevice device, VkPhysicalDevice physicalDevice,
    VkDeviceSize stagingBlockSize, VkDeviceSize memBlockSize)
{
    deviceMemoryAllocator = new VulkanDeviceMemoryAllocator(device, physicalDevice, memBlockSize);
    VulkanResourceAllocator::init(device, physicalDevice, deviceMemoryAllocator, stagingBlockSize);
}

void
VulkanResourceAllocatorDma::deinit()
{
    VulkanResourceAllocator::deinit();
    delete deviceMemoryAllocator;
    deviceMemoryAllocator = nullptr;
}

const VulkanDeviceMemoryUsage &
VulkanResourceAllocatorDma::getUsage() const
{
    return deviceMemoryAllocator->getUsage();
}
