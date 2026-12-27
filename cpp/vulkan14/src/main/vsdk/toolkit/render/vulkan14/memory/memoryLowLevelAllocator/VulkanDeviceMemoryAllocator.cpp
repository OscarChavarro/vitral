
#include "vsdk/toolkit/render/vulkan14/common/VulkanUnsignedMath.h"
#include <cstdio>
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/render/vulkan14/debug/VulkanDebugUtil.h"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanDeviceMemoryAllocator.h"
bool
VulkanDeviceMemoryAllocator::fillMemoryAllocateInfo(const VkPhysicalDeviceMemoryProperties &memoryProperties,
    const VkMemoryRequirements &memReqs, VkMemoryPropertyFlags properties,
    VkMemoryAllocateInfo &memInfo, bool preferDevice)
{
    memInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    memInfo.pNext = nullptr;

    if (!memReqs.size) {
        memInfo.allocationSize = 0;
        memInfo.memoryTypeIndex = ~0;
        return true;
    }

    for (uint32_t uint32TMemoryTypeIndex = 0;
         uint32TMemoryTypeIndex < memoryProperties.memoryTypeCount;
         ++uint32TMemoryTypeIndex) {
        if ((memReqs.memoryTypeBits & (1 << uint32TMemoryTypeIndex))

            &&
            ((properties &&
                 (memoryProperties.memoryTypes[uint32TMemoryTypeIndex].propertyFlags &
                     properties) == properties)

                ||
                (memoryProperties.memoryTypes[uint32TMemoryTypeIndex].propertyFlags ==
                    properties))) {
            memInfo.allocationSize = memReqs.size;
            memInfo.memoryTypeIndex = uint32TMemoryTypeIndex;
            return true;
        }
    }

    if (properties == 0) {

        return fillMemoryAllocateInfo(memoryProperties, memReqs,
            preferDevice ? VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
                         : VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
            memInfo);
    }

    return false;
}

class VulkanDmaMemoryHandle : public VulkanMemHandleBase {
  public:
    VulkanDmaMemoryHandle() = default;
    VulkanDmaMemoryHandle(const VulkanDmaMemoryHandle &) = default;
    VulkanDmaMemoryHandle(VulkanDmaMemoryHandle &&) = default;

    VulkanDmaMemoryHandle &operator=(const VulkanDmaMemoryHandle &) = default;
    VulkanDmaMemoryHandle &operator=(VulkanDmaMemoryHandle &&) = default;

    const VulkanAllocationID &
    getAllocationID() const
    {
        return allocationID;
    };

  private:
    friend class VulkanDeviceMemoryAllocator;
    VulkanDmaMemoryHandle(const VulkanAllocationID &allocation) : allocationID(allocation)
    {
    }

    VulkanAllocationID allocationID;
};

static VulkanDmaMemoryHandle *
castDMAMemoryHandle(VulkanMemHandle memHandle)
{
    if (!memHandle) {
        return nullptr;
    }
    return static_cast<VulkanDmaMemoryHandle *>(memHandle);
}

VulkanMemHandle
VulkanDeviceMemoryAllocator::allocMemory(
    const VulkanMemAllocateInfo &allocInfo, VkResult *pResult)
{
    VulkanBakedAllocateInfo bakedInfo;
    VulkanMemAllocateInfo::fillBakedAllocateInfo(vkPhysicalDeviceMemoryProperties, allocInfo, bakedInfo);
    VulkanDeviceMemoryAllocatorState state = stateDefault;
    state.uint32TAllocateDeviceMask |= bakedInfo.flagsInfo.deviceMask;
    state.vkMemoryAllocateFlags |= bakedInfo.flagsInfo.flags;

    VkResult result;
    bool isDedicatedAllocation =
        allocInfo.getDedicatedBuffer() || allocInfo.getDedicatedImage();

    auto dmaHandle = allocInternal(allocInfo.getMemoryRequirements(),
        allocInfo.getMemoryProperties(), !allocInfo.getTilingOptimal(),
        isDedicatedAllocation ? &bakedInfo.dedicatedInfo : nullptr, result,
        true, state);

    if (pResult) {
        *pResult = result;
    }

    if (dmaHandle) {
        VulkanDmaMemoryHandle *dmaMemHandle = new VulkanDmaMemoryHandle(dmaHandle);

        return dmaMemHandle;
    }

    return nullptr;
}

void
VulkanDeviceMemoryAllocator::freeMemory(VulkanMemHandle memHandle)
{
    if (!memHandle) {
        return;
    }

    auto dmaHandle = castDMAMemoryHandle(memHandle);
    if (!(dmaHandle)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    free(dmaHandle->getAllocationID());

    delete dmaHandle;
}

VulkanMemInfo
VulkanDeviceMemoryAllocator::getMemoryInfo(VulkanMemHandle memHandle) const
{
    VulkanMemInfo info;

    auto dmaHandle = castDMAMemoryHandle(memHandle);
    if (!(dmaHandle)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    const auto &allocInfo = getInfo(dmaHandle->getAllocationID()).allocationData;
    info.memory = allocInfo.vkDeviceMemory;
    info.offset = allocInfo.vkDeviceSizeOffset;
    info.size = allocInfo.vkDeviceSizeSize;

    return info;
};

void *
VulkanDeviceMemoryAllocator::map(VulkanMemHandle memHandle, VkDeviceSize offset,
    VkDeviceSize size, VkResult *pResult)
{
    (void)offset;
    (void)size;
    auto dmaHandle = castDMAMemoryHandle(memHandle);
    if (!(dmaHandle)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    void *ptr = map(dmaHandle->getAllocationID(), pResult);
    return ptr;
}

void
VulkanDeviceMemoryAllocator::unmap(VulkanMemHandle memHandle)
{
    auto dmaHandle = castDMAMemoryHandle(memHandle);
    if (!(dmaHandle)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    unmap(dmaHandle->getAllocationID());
}

VulkanAllocationID
VulkanDeviceMemoryAllocator::createID(VulkanAllocation &allocation, VulkanDeviceMemoryAllocatorBlockID block,
    uint32_t uint32TBlockOffset, uint32_t uint32TBlockSize)
{

    if (uint32TFreeAllocationIndex != INVALID_ID_INDEX) {
        uint32_t index = uint32TFreeAllocationIndex;

        uint32TFreeAllocationIndex =
            vectorAllocationInfo.get(index).allocationID.instantiate((uint32_t)index);
        vectorAllocationInfo.get(index).allocationData = allocation;
        vectorAllocationInfo.get(index).deviceMemoryAllocatorBlockID = block;
        vectorAllocationInfo.get(index).uint32TBlockOffset = uint32TBlockOffset;
        vectorAllocationInfo.get(index).uint32TBlockSize = uint32TBlockSize;
        return vectorAllocationInfo.get(index).allocationID;
    }

    VulkanDeviceMemoryAllocationInfo info;
    info.allocationData = allocation;
    info.allocationID.instantiate((uint32_t)vectorAllocationInfo.size());
    info.deviceMemoryAllocatorBlockID = block;
    info.uint32TBlockOffset = uint32TBlockOffset;
    info.uint32TBlockSize = uint32TBlockSize;

    vectorAllocationInfo.add(info);

    return info.allocationID;
}

void
VulkanDeviceMemoryAllocator::destroyID(VulkanAllocationID id)
{
    if (!(vectorAllocationInfo.get(id.index).allocationID.isEqual(id))) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    vectorAllocationInfo.get(id.index).allocationID.instantiate(uint32TFreeAllocationIndex);
    uint32TFreeAllocationIndex = id.index;
}

void
VulkanDeviceMemoryAllocator::init(VkDevice device, VkPhysicalDevice physicalDevice,
    VkDeviceSize uint32TBlockSize, VkDeviceSize maxSize)
{
    if (!(!this->device)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    this->device = device;
    this->physicalDevice = physicalDevice;

    vkDeviceSizeBlock = uint32TBlockSize ? uint32TBlockSize : VULKAN14_DEFAULT_MEMORY_BLOCKSIZE;

    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &vkPhysicalDeviceMemoryProperties);
    usage = VulkanDeviceMemoryUsage();

    VkPhysicalDeviceProperties2 prop2{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    VkPhysicalDeviceMaintenance3Properties vkProp{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_3_PROPERTIES};
    prop2.pNext = &vkProp;
    vkGetPhysicalDeviceProperties2(physicalDevice, &prop2);
    maximumAllocationSize = maxSize > 0
                              ? VulkanUnsignedMath::min(maxSize, vkProp.maxMemoryAllocationSize)
                              : vkProp.maxMemoryAllocationSize;

    if (!(vectorBlock.size() == 0)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (!(vectorAllocationInfo.size() == 0)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
}

void
VulkanDeviceMemoryAllocator::deinit()
{
    if (!device) {
        return;
    }

    for (long int i = 0; i < vectorBlock.size(); i++) {
        const auto &it = vectorBlock.get(i);
        if (it.uint8TPMapped) {
            if (!("not all blocks were unmapped properly")) {
                fprintf(
                    stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
            }
            if (it.mem) {
                vkUnmapMemory(device, it.mem);
            }
        }
        if (it.mem) {
            if (it.boolIsFirst && boolKeepFirst) {
                vkFreeMemory(device, it.mem, nullptr);
            } else {
                if (!("not all blocks were freed properly")) {
                    fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__,
                        __LINE__);
                }
            }
        }
    }

    for (long int i = 0; i < vectorAllocationInfo.size(); i++) {
        if (vectorAllocationInfo.get(i).allocationID.index == (uint32_t)i) {
            if (!(false && i && "AllocationID not freed")) {
                fprintf(
                    stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
            }
        }
    }

    vectorAllocationInfo.clear();
    vectorBlock.clear();
    resizeBlocks(0);

    uint32TFreeBlockIndex = INVALID_ID_INDEX;
    uint32TFreeAllocationIndex = INVALID_ID_INDEX;
    device = VK_NULL_HANDLE;
}

VkDeviceSize
VulkanDeviceMemoryAllocator::getMaximumAllocationSize() const
{
    return maximumAllocationSize;
}

const VulkanDeviceMemoryUsage &
VulkanDeviceMemoryAllocator::getUsage() const
{
    return usage;
}

bool
VulkanDeviceMemoryAllocator::isDeviceLocal(uint32_t memoryTypeIndex) const
{
    const uint32_t heap = vkPhysicalDeviceMemoryProperties.memoryTypes[memoryTypeIndex].heapIndex;
    return (vkPhysicalDeviceMemoryProperties.memoryHeaps[heap].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0;
}

VkDevice
VulkanDeviceMemoryAllocator::getDevice() const
{
    return device;
}

VkPhysicalDevice
VulkanDeviceMemoryAllocator::getPhysicalDevice() const
{
    return physicalDevice;
}

VulkanAllocationID
VulkanDeviceMemoryAllocator::allocInternal(const VkMemoryRequirements &memReqs,
    VkMemoryPropertyFlags memProps, bool boolIsLinear,
    const VkMemoryDedicatedAllocateInfo *dedicated, VkResult &result,
    bool preferDevice, const VulkanDeviceMemoryAllocatorState &state)
{
    VkMemoryAllocateInfo memInfo;

    result = VK_SUCCESS;

    if (memReqs.size > maximumAllocationSize ||
        !fillMemoryAllocateInfo(
            vkPhysicalDeviceMemoryProperties, memReqs, memProps, memInfo, preferDevice)) {
        result = VK_ERROR_OUT_OF_DEVICE_MEMORY;
        return VulkanAllocationID();
    }

    bool boolIsFirst = !dedicated;
    bool uint32TMappable = (memProps & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0;

    if (!dedicated) {

        for (long int i = 0; i < vectorBlock.size(); i++) {
            auto &block = vectorBlock.get(i);
            if (!block.mem ||
                block.uint32TMemoryTypeIndex != memInfo.memoryTypeIndex ||
                boolIsLinear != block.boolIsLinear ||
                block.vkMemoryAllocateFlags != state.vkMemoryAllocateFlags ||
                block.uint32TAllocateDeviceMask != state.uint32TAllocateDeviceMask ||
                (!block.uint32TMappable && uint32TMappable)) {
                continue;
            }

            boolIsFirst = false;

            uint32_t uint32TBlockSize;
            uint32_t uint32TBlockOffset;
            uint32_t offset;

            if (block.rangeAllocator256.subAllocate((uint32_t)memReqs.size,
                    (uint32_t)memReqs.alignment, uint32TBlockOffset, offset,
                    uint32TBlockSize)) {
                block.uint32TAllocationCount++;
                block.vkDeviceSizeUsedSize += uint32TBlockSize;

                VulkanAllocation allocation;
                allocation.vkDeviceMemory = block.mem;
                allocation.vkDeviceSizeOffset = offset;
                allocation.vkDeviceSizeSize = memReqs.size;

                vkDeviceSizeUsed += uint32TBlockSize;
                if (isDeviceLocal(block.uint32TMemoryTypeIndex)) {
                    usage.addRequested(uint32TBlockSize);
                }

                return createID(allocation, block.id, uint32TBlockOffset, uint32TBlockSize);
            }
        }
    }

    VulkanDeviceMemoryAllocatorBlockID id;
    if (uint32TFreeBlockIndex != INVALID_ID_INDEX) {
        VulkanDeviceMemoryAllocatorBlock &block = vectorBlock.get(uint32TFreeBlockIndex);
        uint32TFreeBlockIndex = block.id.instantiate(uint32TFreeBlockIndex);
        id = block.id;
    } else {
        uint32_t newIndex = (uint32_t)vectorBlock.size();
        vectorBlock.add(VulkanDeviceMemoryAllocatorBlock{});
        resizeBlocks(newIndex + 1);
        VulkanDeviceMemoryAllocatorBlock &block = vectorBlock.get(newIndex);
        block.id.instantiate(newIndex);
        id = block.id;
    }

    VulkanDeviceMemoryAllocatorBlock &block = vectorBlock.get(id.index);

    if (memReqs.size > ((vkDeviceSizeBlock * 2) / 3)) {
        block.vkDeviceSizeAllocationSize = memReqs.size;
    } else if (dedicated) {
        block.vkDeviceSizeAllocationSize = memReqs.size;
        memInfo.pNext = dedicated;
    } else {
        block.vkDeviceSizeAllocationSize = VulkanUnsignedMath::max(vkDeviceSizeBlock, memReqs.size);
    }

    VkMemoryAllocateFlagsInfo memFlags = {
        VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
    if (state.vkMemoryAllocateFlags) {
        memFlags.pNext = memInfo.pNext;
        memFlags.deviceMask = state.uint32TAllocateDeviceMask;
        memFlags.flags = state.vkMemoryAllocateFlags;
        memInfo.pNext = &memFlags;
    }

    block.vkDeviceSizeAllocationSize =
        block.rangeAllocator256.alignedSize((uint32_t)block.vkDeviceSizeAllocationSize);
    block.uint32TMemoryTypeIndex = memInfo.memoryTypeIndex;
    block.rangeAllocator256.init((uint32_t)block.vkDeviceSizeAllocationSize);
    block.boolIsLinear = boolIsLinear;
    block.boolIsFirst = boolIsFirst;
    block.boolIsDedicated = dedicated != nullptr;
    block.vkMemoryAllocateFlags = state.vkMemoryAllocateFlags;
    block.uint32TAllocateDeviceMask = state.uint32TAllocateDeviceMask;

    memInfo.allocationSize = block.vkDeviceSizeAllocationSize;

    result = allocBlockMemory(id, memInfo, block.mem);

    if (result == VK_SUCCESS) {
        VulkanDebugUtil(device).setObjectName(block.mem, stringDebugName);

        vkDeviceSizeAllocated += block.vkDeviceSizeAllocationSize;

        uint32_t offset;
        uint32_t uint32TBlockSize;
        uint32_t uint32TBlockOffset;

        block.rangeAllocator256.subAllocate((uint32_t)memReqs.size,
            (uint32_t)memReqs.alignment, uint32TBlockOffset, offset, uint32TBlockSize);

        block.uint32TAllocationCount = 1;
        block.vkDeviceSizeUsedSize = uint32TBlockSize;
        block.uint32TMapCount = 0;
        block.uint8TPMapped = nullptr;
        block.uint32TMappable = uint32TMappable;

        VulkanAllocation allocation;
        allocation.vkDeviceMemory = block.mem;
        allocation.vkDeviceSizeOffset = offset;
        allocation.vkDeviceSizeSize = memReqs.size;

        vkDeviceSizeUsed += uint32TBlockSize;
        if (isDeviceLocal(block.uint32TMemoryTypeIndex)) {
            usage.addCommitted(block.vkDeviceSizeAllocationSize);
            usage.addRequested(uint32TBlockSize);
        }

        uint32TActiveBlockCount++;

        return createID(allocation, id, uint32TBlockOffset, uint32TBlockSize);
    }

    uint32TFreeBlockIndex = block.id.instantiate(uint32TFreeBlockIndex);

    if (boolAllowDowngrade && result == VK_ERROR_OUT_OF_DEVICE_MEMORY &&
        ((memProps == VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) ||
            (memProps == 0 && preferDevice))) {

        const VulkanAllocationID downgraded = allocInternal(
            memReqs, 0, boolIsLinear, dedicated, result, !preferDevice, state);
        if (result == VK_SUCCESS && preferDevice) {
            usage.addDowngraded(memReqs.size);
        }
        return downgraded;
    }
    return VulkanAllocationID();
}

void
VulkanDeviceMemoryAllocator::free(VulkanAllocationID allocationID)
{
    const VulkanDeviceMemoryAllocationInfo &info = getInfo(allocationID);
    VulkanDeviceMemoryAllocatorBlock &block = getBlock(info.deviceMemoryAllocatorBlockID);

    destroyID(allocationID);

    vkDeviceSizeUsed -= info.uint32TBlockSize;
    if (isDeviceLocal(block.uint32TMemoryTypeIndex)) {
        usage.removeRequested(info.uint32TBlockSize);
    }
    block.rangeAllocator256.subFree(info.uint32TBlockOffset, info.uint32TBlockSize);
    block.uint32TAllocationCount--;
    block.vkDeviceSizeUsedSize -= info.uint32TBlockSize;

    if (block.uint32TAllocationCount == 0 && !(block.boolIsFirst && boolKeepFirst)) {
        if (!(block.vkDeviceSizeUsedSize == 0)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        if (!(!block.uint8TPMapped)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        freeBlockMemory(info.deviceMemoryAllocatorBlockID, block.mem);
        block.mem = VK_NULL_HANDLE;
        block.boolIsFirst = false;

        vkDeviceSizeAllocated -= block.vkDeviceSizeAllocationSize;
        if (isDeviceLocal(block.uint32TMemoryTypeIndex)) {
            usage.removeCommitted(block.vkDeviceSizeAllocationSize);
        }
        block.rangeAllocator256.deinit();

        uint32TFreeBlockIndex = block.id.instantiate(uint32TFreeBlockIndex);
        uint32TActiveBlockCount--;
    }
}

void *
VulkanDeviceMemoryAllocator::map(VulkanAllocationID allocationID, VkResult *pResult)
{
    const VulkanDeviceMemoryAllocationInfo &info = getInfo(allocationID);
    VulkanDeviceMemoryAllocatorBlock &block = getBlock(info.deviceMemoryAllocatorBlockID);

    if (!(block.uint32TMappable)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    block.uint32TMapCount++;

    if (!block.uint8TPMapped) {
        VkResult result = vkMapMemory(device, block.mem, 0,
            block.vkDeviceSizeAllocationSize, 0, (void **)&block.uint8TPMapped);
        if (pResult) {
            *pResult = result;
        }
    }
    return block.uint8TPMapped + info.allocationData.vkDeviceSizeOffset;
}

void
VulkanDeviceMemoryAllocator::unmap(VulkanAllocationID allocationID)
{
    const VulkanDeviceMemoryAllocationInfo &info = getInfo(allocationID);
    VulkanDeviceMemoryAllocatorBlock &block = getBlock(info.deviceMemoryAllocatorBlockID);

    if (!(block.uint8TPMapped)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    if (--block.uint32TMapCount == 0) {
        block.uint8TPMapped = nullptr;
        vkUnmapMemory(device, block.mem);
    }
}
