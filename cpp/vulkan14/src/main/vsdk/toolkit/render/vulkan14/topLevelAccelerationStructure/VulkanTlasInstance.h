#ifndef __VULKAN_TLAS_INSTANCE__
#define __VULKAN_TLAS_INSTANCE__

#include <cstdint>
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"

/**
One instance of the top level acceleration structure, described with library
terms only: the application maps its own scene model (objects, bodies,
materials) to a list of these, and
`VulkanTopLevelAccelerationStructureBuilder` turns the list into
`VkAccelerationStructureInstanceKHR` records.

The three indices are independent on purpose, as in Vulkan: several instances
may share one BLAS (`blasId`) while each one reaches its own scene data
(`customIndex`, `gl_InstanceCustomIndexEXT` in the shaders) and its own hit
group (`sbtRecordOffset`).
*/
class VulkanTlasInstance {
  public:
    /** Object to world transform (only the upper 3x4 part is used) */
    Matrix4x4f transform{};
    /** Index of the BLAS in `VulkanRaytracingBuilderKhr::buildBlas` input */
    uint32_t blasId{0};
    /** 24 bits value visible as `gl_InstanceCustomIndexEXT` */
    uint32_t customIndex{0};
    /** 8 bits visibility mask, tested against the `cullMask` of each ray */
    uint32_t mask{0xFF};
    /** Hit group offset of the instance in the shader binding table */
    uint32_t sbtRecordOffset{0};
    VkGeometryInstanceFlagsKHR flags{
        VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR};
};

#endif
