#ifndef __VULKAN_TOP_LEVEL_ACCELERATION_STRUCTURE_BUILDER__
#define __VULKAN_TOP_LEVEL_ACCELERATION_STRUCTURE_BUILDER__

#include <vulkan/vulkan_core.h>

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRaytracingBuilderKhr.h"
#include "vsdk/toolkit/render/vulkan14/topLevelAccelerationStructure/VulkanTlasInstance.h"

/**
Builds (or updates in place) the top level acceleration structure from a
list of `VulkanTlasInstance`. It does not know the application scene model.
*/
class VulkanTopLevelAccelerationStructureBuilder {
  public:
    /**
    @param instances instances to place in the TLAS; each `blasId` must
    name a BLAS already built by `raytracingBuilderKHR`
    @param update refit the existing TLAS instead of building a new one
    (only honored after a first build, and only valid when the instance
    count and BLAS references are unchanged)
    */
    void createTopLevelAS(const java::ArrayList<VulkanTlasInstance> &instances,
        VulkanRaytracingBuilderKhr &raytracingBuilderKHR, bool update = false);

    VkAccelerationStructureKHR getAccelerationStructure(
        const VulkanRaytracingBuilderKhr &raytracingBuilderKHR) const;

    void reset();

    static VkAccelerationStructureInstanceKHR toAccelerationStructureInstance(
        const VulkanTlasInstance &instance, VkDeviceAddress blasAddress);

  private:
    bool boolHasBuiltTlas{false};
};

#endif
