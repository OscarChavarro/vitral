#include "vsdk/toolkit/render/vulkan14/common/VulkanUnsignedMath.h"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanScratchSizeInfo.h"
#include "java/util/ArrayList.txx"


#include "vsdk/toolkit/render/vulkan14/common/VulkanAlignmentUtils.h"


VulkanScratchSizeInfo
calculateScratchAlignedSizes(
    const java::ArrayList<VulkanAccelerationStructureBuildData> &buildData,
    uint32_t minAlignment)
{
    VkDeviceSize maxScratch{0};
    VkDeviceSize totalScratch{0};

    for (long int i = 0; i < buildData.size(); i++) {
        const auto &vkAccelerationStructureBuildGeometryInfoKHR =
            const_cast<java::ArrayList<VulkanAccelerationStructureBuildData> &>(
                buildData).get(i);
        VkDeviceSize alignedSize = VulkanAlignmentUtils::alignUp(
            vkAccelerationStructureBuildGeometryInfoKHR.vkAccelerationStructureBuildSizesInfoKHR.buildScratchSize, minAlignment);

        maxScratch = VulkanUnsignedMath::max(maxScratch, alignedSize);
        totalScratch += alignedSize;
    }

    return {maxScratch, totalScratch};
}
