#ifndef __VULKAN_ACCELERATION_STRUCTURE_ALLOCATOR__
#define __VULKAN_ACCELERATION_STRUCTURE_ALLOCATOR__

#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanAccelKHRResource.h"

class VulkanAccelerationStructureAllocator {
  public:

    static VulkanAccelKHRResource createAccelerationStructureResource(
        VkDevice device, VulkanResourceAllocator *resourceAllocator,
        const VkAccelerationStructureCreateInfoKHR &createInfo);

    static void destroyAccelerationStructureResource(VkDevice device,
        VulkanResourceAllocator *resourceAllocator, VulkanAccelKHRResource &accelerationStructure);

};

#endif
