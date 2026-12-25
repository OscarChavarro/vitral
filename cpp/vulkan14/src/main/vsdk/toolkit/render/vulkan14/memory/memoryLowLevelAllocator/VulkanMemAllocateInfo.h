#ifndef __VULKAN_MEM_ALLOCATE_INFO__
#define __VULKAN_MEM_ALLOCATE_INFO__

#include <vulkan/vulkan_core.h>

class VulkanBakedAllocateInfo;

class VulkanMemAllocateInfo {
  public:
    VulkanMemAllocateInfo(const VkMemoryRequirements &memReqs,
        VkMemoryPropertyFlags memProps = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        bool isTilingOptimal = false);

    VulkanMemAllocateInfo(VkDevice device, VkBuffer buffer,
        VkMemoryPropertyFlags memProps = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    VulkanMemAllocateInfo(VkDevice device, VkImage image,
        VkMemoryPropertyFlags memProps = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        bool allowDedicatedAllocation = true);

    VulkanMemAllocateInfo &setTilingOptimal(bool isTilingOptimal);
    VulkanMemAllocateInfo &setDedicatedImage(VkImage image);
    VulkanMemAllocateInfo &setDedicatedBuffer(VkBuffer buffer);
    VulkanMemAllocateInfo &setAllocationFlags(VkMemoryAllocateFlags flags);

    VkImage
    getDedicatedImage() const
    {
        return dedicatedImage;
    }
    VkBuffer
    getDedicatedBuffer() const
    {
        return dedicatedBuffer;
    }
    VkMemoryAllocateFlags
    getAllocationFlags() const
    {
        return allocationFlags;
    }
    bool
    getTilingOptimal() const
    {
        return tilingOptimal;
    }
    const VkMemoryRequirements &
    getMemoryRequirements() const
    {
        return memoryRequirements;
    }
    const VkMemoryPropertyFlags &
    getMemoryProperties() const
    {
        return memoryProperties;
    }

    /** Index of a memory type in `typeBits` with all the `properties` */
    static uint32_t findMemoryType(
        const VkPhysicalDeviceMemoryProperties &memoryProperties,
        uint32_t typeBits, const VkMemoryPropertyFlags &properties);

    /** Fills `baked` (allocation, dedicated and flags infos) from `info` */
    static bool fillBakedAllocateInfo(
        const VkPhysicalDeviceMemoryProperties &physMemProps,
        const VulkanMemAllocateInfo &info, VulkanBakedAllocateInfo &baked);

  private:
    VkBuffer dedicatedBuffer{VK_NULL_HANDLE};
    VkImage dedicatedImage{VK_NULL_HANDLE};
    VkMemoryAllocateFlags allocationFlags{0};
    VkMemoryRequirements memoryRequirements{0, 0, 0};
    VkMemoryPropertyFlags memoryProperties{0};
    bool tilingOptimal{false};
};

#endif
