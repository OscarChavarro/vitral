#ifndef __VULKAN_SCRATCH_SIZE_INFO__
#define __VULKAN_SCRATCH_SIZE_INFO__

#include "java/util/ArrayList.h"

#include <vulkan/vulkan_core.h>
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructureBuildData.h"

class VulkanScratchSizeInfo {
  public:
    VkDeviceSize maxScratch;
    VkDeviceSize totalScratch;
};

VulkanScratchSizeInfo calculateScratchAlignedSizes(
    const java::ArrayList<VulkanAccelerationStructureBuildData> &buildData,
    uint32_t minAlignment);

#endif
