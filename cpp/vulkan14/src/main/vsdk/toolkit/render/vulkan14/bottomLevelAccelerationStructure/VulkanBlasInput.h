#ifndef __VULKAN_BLAS_INPUT__
#define __VULKAN_BLAS_INPUT__

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

class VulkanBlasInput {
  public:
    VulkanBlasInput() = default;
    VulkanBlasInput(const VulkanBlasInput &src)
    {
        copyArrayList(src.vectorVkAccelerationStructureGeometryKHR,
            vectorVkAccelerationStructureGeometryKHR);
        copyArrayList(src.vectorVkAccelerationStructureBuildRangeInfoKHR,
            vectorVkAccelerationStructureBuildRangeInfoKHR);
        vkBuildAccelerationStructureFlagsKHR =
            src.vkBuildAccelerationStructureFlagsKHR;
    }
    VulkanBlasInput &
    operator=(const VulkanBlasInput &src)
    {
        if (this == &src) {
            return *this;
        }
        copyArrayList(src.vectorVkAccelerationStructureGeometryKHR,
            vectorVkAccelerationStructureGeometryKHR);
        copyArrayList(src.vectorVkAccelerationStructureBuildRangeInfoKHR,
            vectorVkAccelerationStructureBuildRangeInfoKHR);
        vkBuildAccelerationStructureFlagsKHR =
            src.vkBuildAccelerationStructureFlagsKHR;
        return *this;
    }

    java::ArrayList<VkAccelerationStructureGeometryKHR>
        vectorVkAccelerationStructureGeometryKHR;
    java::ArrayList<VkAccelerationStructureBuildRangeInfoKHR>
        vectorVkAccelerationStructureBuildRangeInfoKHR;
    VkBuildAccelerationStructureFlagsKHR
        vkBuildAccelerationStructureFlagsKHR{0};

    /**
    Indexed triangle list (32 bit indices) already in device memory, for a
    triangle BLAS. `vertexStride` is the size of one vertex record; the
    position is read with `vertexFormat` at its start.
    */
    static VulkanBlasInput
    fromTriangles(VkDeviceAddress vertexAddress, VkDeviceSize vertexStride,
        uint32_t vertexCount, VkDeviceAddress indexAddress, uint32_t indexCount,
        VkFormat vertexFormat = VK_FORMAT_R32G32B32_SFLOAT,
        VkGeometryFlagsKHR geometryFlags = VK_GEOMETRY_OPAQUE_BIT_KHR)
    {
        VkAccelerationStructureGeometryTrianglesDataKHR triangles{
            VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR};
        triangles.vertexFormat = vertexFormat;
        triangles.vertexData.deviceAddress = vertexAddress;
        triangles.vertexStride = vertexStride;
        triangles.indexType = VK_INDEX_TYPE_UINT32;
        triangles.indexData.deviceAddress = indexAddress;
        triangles.maxVertex = vertexCount > 0 ? vertexCount - 1 : 0;

        VkAccelerationStructureGeometryKHR geometry{
            VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
        geometry.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
        geometry.flags = geometryFlags;
        geometry.geometry.triangles = triangles;

        VkAccelerationStructureBuildRangeInfoKHR range{};
        range.primitiveCount = indexCount / 3;

        VulkanBlasInput input;
        input.vectorVkAccelerationStructureGeometryKHR.add(geometry);
        input.vectorVkAccelerationStructureBuildRangeInfoKHR.add(range);
        return input;
    }

    /**
    Axis aligned boxes (`VkAabbPositionsKHR` records, `stride` bytes apart)
    already in device memory, for a procedural BLAS: each box is one
    primitive, tested by the intersection shader of its hit group.
    */
    static VulkanBlasInput
    fromAabbs(VkDeviceAddress aabbAddress, uint32_t aabbCount,
        VkDeviceSize stride = sizeof(VkAabbPositionsKHR),
        VkGeometryFlagsKHR geometryFlags = VK_GEOMETRY_OPAQUE_BIT_KHR)
    {
        VkAccelerationStructureGeometryAabbsDataKHR aabbs{
            VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_AABBS_DATA_KHR};
        aabbs.data.deviceAddress = aabbAddress;
        aabbs.stride = stride;

        VkAccelerationStructureGeometryKHR geometry{
            VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
        geometry.geometryType = VK_GEOMETRY_TYPE_AABBS_KHR;
        geometry.flags = geometryFlags;
        geometry.geometry.aabbs = aabbs;

        VkAccelerationStructureBuildRangeInfoKHR range{};
        range.primitiveCount = aabbCount;

        VulkanBlasInput input;
        input.vectorVkAccelerationStructureGeometryKHR.add(geometry);
        input.vectorVkAccelerationStructureBuildRangeInfoKHR.add(range);
        return input;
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
