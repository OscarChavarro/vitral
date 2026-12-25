#ifndef __VULKAN_BLAS_BUILDER__
#define __VULKAN_BLAS_BUILDER__

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructureBuildData.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanAccelKHRResource.h"

class VulkanBlasBuilder {
  public:
    VulkanBlasBuilder(VulkanResourceAllocator *allocator, VkDevice device);
    ~VulkanBlasBuilder();

    bool cmdCreateParallelBlas(VkCommandBuffer cmd,
        java::ArrayList<VulkanAccelerationStructureBuildData> &blasBuildData,
        java::ArrayList<VulkanAccelKHRResource> &blasAccel,
        const java::ArrayList<VkDeviceAddress> &scratchAddress,
        VkDeviceSize hintMaxBudget = 512000000);

    void cmdCompactBlas(VkCommandBuffer cmd,
        java::ArrayList<VulkanAccelerationStructureBuildData> &blasBuildData,
        java::ArrayList<VulkanAccelKHRResource> &blasAccel);

    void destroyNonCompactedBlas();
    void destroy();

    VkDeviceSize getScratchSize(VkDeviceSize hintMaxBudget,
        const java::ArrayList<VulkanAccelerationStructureBuildData> &buildData,
        uint32_t minAlignment = 128) const;

    void getScratchAddresses(VkDeviceSize hintMaxBudget,
        const java::ArrayList<VulkanAccelerationStructureBuildData> &buildData,
        VkDeviceAddress scratchBufferAddress,
        java::ArrayList<VkDeviceAddress> &scratchAddresses,
        uint32_t minAlignment = 128);

  private:
    void destroyQueryPool();
    void createQueryPool(uint32_t maxBlasCount);
    void initializeQueryPoolIfNeeded(
        const java::ArrayList<VulkanAccelerationStructureBuildData> &blasBuildData);
    VkDeviceSize buildAccelerationStructures(VkCommandBuffer cmd,
        java::ArrayList<VulkanAccelerationStructureBuildData> &blasBuildData,
        java::ArrayList<VulkanAccelKHRResource> &blasAccel,
        const java::ArrayList<VkDeviceAddress> &scratchAddress,
        VkDeviceSize hintMaxBudget, VkDeviceSize currentBudget,
        uint32_t &currentQueryIdx);

    VkDevice vkDevice;
    VulkanResourceAllocator *resourceAllocator = nullptr;
    VkQueryPool vkQueryPool = VK_NULL_HANDLE;
    uint32_t uint32TCurrentBlasIdx{0};
    uint32_t uint32TCurrentQueryIdx{0};
    java::ArrayList<VulkanAccelKHRResource> vectorAccelKHRCleanupBlas;
};

#endif
