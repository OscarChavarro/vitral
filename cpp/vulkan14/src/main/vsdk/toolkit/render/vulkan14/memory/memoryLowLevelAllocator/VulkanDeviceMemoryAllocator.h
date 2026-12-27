#ifndef __VULKAN_DEVICE_MEMORY_ALLOCATOR__
#define __VULKAN_DEVICE_MEMORY_ALLOCATOR__

#include <cstdio>
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanAllocationID.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanDeviceMemoryAllocatorBlockID.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanRangeAllocator.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanAllocation.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanDeviceMemoryAllocationInfo.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanDeviceMemoryAllocatorBlock.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanDeviceMemoryAllocatorState.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanDeviceMemoryUsage.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemAllocator.h"

#include <vulkan/vulkan_core.h>

#define VULKAN14_DEFAULT_MEMORY_BLOCKSIZE (VkDeviceSize(128) * 1024 * 1024)


class VulkanDeviceMemoryAllocator : public VulkanMemAllocator {
  public:
    static const uint32_t INVALID_ID_INDEX = VulkanAllocationID::INVALID_INDEX;

    /**
    Fills `memInfo` with a memory type of `memoryProperties` compatible with
    `memReqs` and `properties` (device local first when `preferDevice`).
    */
    static bool fillMemoryAllocateInfo(
        const VkPhysicalDeviceMemoryProperties &memoryProperties,
        const VkMemoryRequirements &memReqs, VkMemoryPropertyFlags properties,
        VkMemoryAllocateInfo &memInfo, bool preferDevice = true);

    VulkanDeviceMemoryAllocator(VulkanDeviceMemoryAllocator const &) = delete;
    VulkanDeviceMemoryAllocator &operator=(VulkanDeviceMemoryAllocator const &) = delete;

    virtual ~VulkanDeviceMemoryAllocator()
    {
#ifndef NDEBUG

        if (!(vectorBlock.size() == 0 || boolKeepFirst)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
#endif
        deinit();
    }

    VulkanDeviceMemoryAllocator()
    {
        stringDebugName = java::String("DeviceMemoryAllocator:") +
            java::String::valueOf(static_cast<unsigned long long>(reinterpret_cast<uint64_t>(this)));
    }
    VulkanDeviceMemoryAllocator(VkDevice device, VkPhysicalDevice physicalDevice,
        VkDeviceSize uint32TBlockSize = VULKAN14_DEFAULT_MEMORY_BLOCKSIZE,
        VkDeviceSize maxSize = 0)
    {
        init(device, physicalDevice, uint32TBlockSize, maxSize);
    }

    void init(VkDevice device, VkPhysicalDevice physicalDevice,
        VkDeviceSize uint32TBlockSize = VULKAN14_DEFAULT_MEMORY_BLOCKSIZE,
        VkDeviceSize maxSize = 0);

    void deinit();

    virtual VkDeviceSize getMaximumAllocationSize() const override;

    virtual VulkanMemHandle allocMemory(
        const VulkanMemAllocateInfo &allocInfo, VkResult *pResult = nullptr) override;
    virtual void freeMemory(VulkanMemHandle memHandle) override;
    virtual VulkanMemInfo getMemoryInfo(VulkanMemHandle memHandle) const override;
    virtual void *map(VulkanMemHandle memHandle, VkDeviceSize offset = 0,
        VkDeviceSize size = VK_WHOLE_SIZE,
        VkResult *pResult = nullptr) override;
    virtual void unmap(VulkanMemHandle memHandle) override;

    virtual VkDevice getDevice() const override;
    virtual VkPhysicalDevice getPhysicalDevice() const override;

    VulkanAllocationID
    alloc(const VkMemoryRequirements &memReqs, VkMemoryPropertyFlags memProps,
        bool boolIsLinear, const VkMemoryDedicatedAllocateInfo *dedicated,
        VkResult &result)
    {
        return allocInternal(memReqs, memProps, boolIsLinear, dedicated, result,
            true, stateDefault);
    }

    VulkanAllocationID
    alloc(const VkMemoryRequirements &memReqs, VkMemoryPropertyFlags memProps,
        bool boolIsLinear, const VkMemoryDedicatedAllocateInfo *dedicated,
        VulkanDeviceMemoryAllocatorState &state, VkResult &result)
    {
        return allocInternal(
            memReqs, memProps, boolIsLinear, dedicated, result, true, state);
    }

    VulkanAllocationID
    alloc(const VkMemoryRequirements &memReqs,
        VkMemoryPropertyFlags memProps = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        bool boolIsLinear = true,
        const VkMemoryDedicatedAllocateInfo *dedicated = nullptr)
    {
        VkResult result;
        return allocInternal(memReqs, memProps, boolIsLinear, dedicated, result,
            true, stateDefault);
    }

    void free(VulkanAllocationID allocationID);

    void *map(VulkanAllocationID allocationID, VkResult *pResult = nullptr);
    void unmap(VulkanAllocationID allocationID);

    /** The memory of the device that this allocator holds since `init` */
    const VulkanDeviceMemoryUsage &getUsage() const;

  protected:



    VkDevice device = VK_NULL_HANDLE;
    VkDeviceSize vkDeviceSizeBlock = 0;
    VkDeviceSize vkDeviceSizeAllocated = 0;
    VkDeviceSize vkDeviceSizeUsed = 0;
    VkDeviceSize maximumAllocationSize = 0;
    VulkanDeviceMemoryUsage usage;

    /** Whether a memory type is of a heap of the device */
    bool isDeviceLocal(uint32_t memoryTypeIndex) const;

    java::ArrayList<VulkanDeviceMemoryAllocatorBlock> vectorBlock;
    java::ArrayList<VulkanDeviceMemoryAllocationInfo> vectorAllocationInfo;

    uint32_t uint32TFreeAllocationIndex = INVALID_ID_INDEX;

    uint32_t uint32TFreeBlockIndex = INVALID_ID_INDEX;
    uint32_t uint32TActiveBlockCount = 0;

    VkPhysicalDeviceMemoryProperties vkPhysicalDeviceMemoryProperties;
    VkPhysicalDevice physicalDevice = NULL;

    VulkanDeviceMemoryAllocatorState stateDefault;

    bool boolAllowDowngrade = true;

    bool boolKeepFirst = true;

    java::String stringDebugName;

    VulkanAllocationID allocInternal(const VkMemoryRequirements &memReqs,
        VkMemoryPropertyFlags memProps, bool boolIsLinear,
        const VkMemoryDedicatedAllocateInfo *dedicated, VkResult &result,
        bool preferDevice, const VulkanDeviceMemoryAllocatorState &state);

    VulkanAllocationID createID(VulkanAllocation &allocation, VulkanDeviceMemoryAllocatorBlockID block,
        uint32_t uint32TBlockOffset, uint32_t uint32TBlockSize);
    void destroyID(VulkanAllocationID id);

    const VulkanDeviceMemoryAllocationInfo &
    getInfo(VulkanAllocationID id) const
    {
        if (!(const_cast<java::ArrayList<VulkanDeviceMemoryAllocationInfo> &>(vectorAllocationInfo)
                  .get(id.index)
                      .allocationID.isEqual(id))) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }

        return const_cast<java::ArrayList<VulkanDeviceMemoryAllocationInfo> &>(vectorAllocationInfo)
            .get(id.index);
    }

    VulkanDeviceMemoryAllocatorBlock &
    getBlock(VulkanDeviceMemoryAllocatorBlockID id)
    {
        VulkanDeviceMemoryAllocatorBlock &block = vectorBlock.get(id.index);
        if (!(block.id.isEqual(id))) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        return block;
    }

    virtual VkResult
    allocBlockMemory(
        VulkanDeviceMemoryAllocatorBlockID id, VkMemoryAllocateInfo &memInfo, VkDeviceMemory &deviceMemory)
    {
        (void)id;
        return vkAllocateMemory(device, &memInfo, nullptr, &deviceMemory);
    }
    virtual void
    freeBlockMemory(VulkanDeviceMemoryAllocatorBlockID id, VkDeviceMemory deviceMemory)
    {
        (void)id;
        vkFreeMemory(device, deviceMemory, nullptr);
    }
    virtual void
    resizeBlocks(uint32_t count)
    {
        (void)count;
    }
};

#endif
