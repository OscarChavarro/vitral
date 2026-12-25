#include "vsdk/toolkit/render/vulkan14/topLevelAccelerationStructure/VulkanTopLevelAccelerationStructureBuilder.h"
#include "java/util/ArrayList.txx"

void
VulkanTopLevelAccelerationStructureBuilder::createTopLevelAS(
    const java::ArrayList<VulkanTlasInstance> &instances,
    VulkanRaytracingBuilderKhr &raytracingBuilderKHR, bool update)
{
    java::ArrayList<VkAccelerationStructureInstanceKHR> tlas;
    tlas.ensureCapacity(instances.size());
    for (long int i = 0; i < instances.size(); i++) {
        const VulkanTlasInstance &instance = instances.get(i);
        tlas.add(toAccelerationStructureInstance(
            instance, raytracingBuilderKHR.getBlasDeviceAddress(instance.blasId)));
    }

    const bool doUpdate = update && boolHasBuiltTlas;
    const VkBuildAccelerationStructureFlagsKHR flags =
        VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR |
        VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR;
    raytracingBuilderKHR.buildTlas(tlas, flags, doUpdate);
    boolHasBuiltTlas = true;
}

VkAccelerationStructureKHR
VulkanTopLevelAccelerationStructureBuilder::getAccelerationStructure(
    const VulkanRaytracingBuilderKhr &raytracingBuilderKHR) const
{
    return raytracingBuilderKHR.getAccelerationStructure();
}

void
VulkanTopLevelAccelerationStructureBuilder::reset()
{
    boolHasBuiltTlas = false;
}

VkAccelerationStructureInstanceKHR
VulkanTopLevelAccelerationStructureBuilder::toAccelerationStructureInstance(
    const VulkanTlasInstance &instance, VkDeviceAddress blasAddress)
{
    VkAccelerationStructureInstanceKHR rayInstance{};
    rayInstance.transform = VulkanAccelerationStructures::toTransformMatrixKHR(instance.transform);
    rayInstance.instanceCustomIndex = instance.customIndex & 0x00FFFFFFu;
    rayInstance.mask = instance.mask & 0xFFu;
    rayInstance.instanceShaderBindingTableRecordOffset =
        instance.sbtRecordOffset & 0x00FFFFFFu;
    rayInstance.flags = instance.flags & 0xFFu;
    rayInstance.accelerationStructureReference = blasAddress;
    return rayInstance;
}
