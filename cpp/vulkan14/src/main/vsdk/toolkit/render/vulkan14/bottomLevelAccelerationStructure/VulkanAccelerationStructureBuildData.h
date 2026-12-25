#ifndef __VULKAN_ACCELERATION_STRUCTURE_BUILD_DATA__
#define __VULKAN_ACCELERATION_STRUCTURE_BUILD_DATA__

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructureGeometryInfo.h"

class VulkanAccelerationStructureBuildData {
  public:
    VulkanAccelerationStructureBuildData() = default;
    VulkanAccelerationStructureBuildData(const VulkanAccelerationStructureBuildData &src)
    {
        vkAccelerationStructureTypeKHR = src.vkAccelerationStructureTypeKHR;
        copyArrayList(src.vectorVkAccelerationStructureGeometryKHR,
            vectorVkAccelerationStructureGeometryKHR);
        copyArrayList(src.vectorVkAccelerationStructureBuildRangeInfoKHR,
            vectorVkAccelerationStructureBuildRangeInfoKHR);
        vkAccelerationStructureBuildGeometryInfoKHR =
            src.vkAccelerationStructureBuildGeometryInfoKHR;
        vkAccelerationStructureBuildSizesInfoKHR =
            src.vkAccelerationStructureBuildSizesInfoKHR;
    }
    VulkanAccelerationStructureBuildData &
    operator=(const VulkanAccelerationStructureBuildData &src)
    {
        if (this == &src) {
            return *this;
        }
        vkAccelerationStructureTypeKHR = src.vkAccelerationStructureTypeKHR;
        copyArrayList(src.vectorVkAccelerationStructureGeometryKHR,
            vectorVkAccelerationStructureGeometryKHR);
        copyArrayList(src.vectorVkAccelerationStructureBuildRangeInfoKHR,
            vectorVkAccelerationStructureBuildRangeInfoKHR);
        vkAccelerationStructureBuildGeometryInfoKHR =
            src.vkAccelerationStructureBuildGeometryInfoKHR;
        vkAccelerationStructureBuildSizesInfoKHR =
            src.vkAccelerationStructureBuildSizesInfoKHR;
        return *this;
    }

    VkAccelerationStructureTypeKHR vkAccelerationStructureTypeKHR =
        VK_ACCELERATION_STRUCTURE_TYPE_MAX_ENUM_KHR;
    java::ArrayList<VkAccelerationStructureGeometryKHR>
        vectorVkAccelerationStructureGeometryKHR;
    java::ArrayList<VkAccelerationStructureBuildRangeInfoKHR>
        vectorVkAccelerationStructureBuildRangeInfoKHR;
    VkAccelerationStructureBuildGeometryInfoKHR
        vkAccelerationStructureBuildGeometryInfoKHR{
        VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
    VkAccelerationStructureBuildSizesInfoKHR
        vkAccelerationStructureBuildSizesInfoKHR{
        VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};

    void addGeometry(const VkAccelerationStructureGeometryKHR &asGeom,
        const VkAccelerationStructureBuildRangeInfoKHR &offset);
    void addGeometry(const VulkanAccelerationStructureGeometryInfo &asGeom);
    VulkanAccelerationStructureGeometryInfo makeInstanceGeometry(
        size_t numInstances, VkDeviceAddress instanceBufferAddr);
    VkAccelerationStructureBuildSizesInfoKHR finalizeGeometry(
        VkDevice device, VkBuildAccelerationStructureFlagsKHR flags);
    VkAccelerationStructureCreateInfoKHR makeCreateInfo() const;
    void cmdBuildAccelerationStructure(VkCommandBuffer cmd,
        VkAccelerationStructureKHR accelerationStructure,
        VkDeviceAddress scratchAddress);
    void cmdUpdateAccelerationStructure(VkCommandBuffer cmd,
        VkAccelerationStructureKHR accelerationStructure,
        VkDeviceAddress scratchAddress);
    bool
    hasCompactFlag() const
    {
        return vkAccelerationStructureBuildGeometryInfoKHR.flags &
               VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR;
    }

  private:
    template <class T>
    static void
    copyArrayList(const java::ArrayList<T> &src, java::ArrayList<T> &dst)
    {
        dst.clear();
        for (long int i = 0; i < src.size(); i++) {
            dst.add(src.get(i));
        }
    }
};

#endif
