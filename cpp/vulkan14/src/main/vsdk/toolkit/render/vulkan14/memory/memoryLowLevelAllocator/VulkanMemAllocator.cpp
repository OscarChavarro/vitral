
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemAllocator.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanBakedAllocateInfo.h"
#include <cstdio>

VkDeviceSize
VulkanMemAllocator::getMaximumAllocationSize() const
{
    VkPhysicalDeviceProperties2 prop2{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    VkPhysicalDeviceMaintenance3Properties vkProp{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_3_PROPERTIES};
    prop2.pNext = &vkProp;
    vkGetPhysicalDeviceProperties2(getPhysicalDevice(), &prop2);
    return vkProp.maxMemoryAllocationSize;
}
