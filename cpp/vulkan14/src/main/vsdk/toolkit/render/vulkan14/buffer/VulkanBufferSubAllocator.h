#ifndef __VULKAN_BUFFER_SUB_ALLOCATOR__
#define __VULKAN_BUFFER_SUB_ALLOCATOR__

#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemAllocator.h"
#include <cstdio>
#include "vsdk/toolkit/render/vulkan14/buffer/VulkanBufferSubAllocatorHandle.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanRangeAllocator.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>
#include "vsdk/toolkit/render/vulkan14/buffer/VulkanBufferSubAllocatorBinding.h"
#include "vsdk/toolkit/render/vulkan14/buffer/VulkanBufferSubAllocatorBlock.h"

class VulkanBufferSubAllocator {
  private:
    static const uint32_t INVALID_ID_INDEX = ~0;
    static const uint32_t BASE_ALIGNMENT = 16;

  public:

    VulkanBufferSubAllocator(VulkanBufferSubAllocator const &) = delete;
    VulkanBufferSubAllocator &operator=(VulkanBufferSubAllocator const &) = delete;

    VulkanBufferSubAllocator()
    {
        stringDebugName = java::String("BufferSubAllocator:") +
            java::String::valueOf(static_cast<unsigned long long>(reinterpret_cast<uint64_t>(this)));
    }
    VulkanBufferSubAllocator(VulkanMemAllocator *memAllocator, VkDeviceSize blockSize,
        VkBufferUsageFlags bufferUsageFlags,
        VkMemoryPropertyFlags memPropFlags =
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        bool mapped = false,
        const java::ArrayList<uint32_t> &sharingQueueFamilyIndices =
            java::ArrayList<uint32_t>())
    {
        init(memAllocator, blockSize, bufferUsageFlags, memPropFlags, mapped,
            sharingQueueFamilyIndices);
    }

    ~VulkanBufferSubAllocator() { deinit(); }

    void init(VulkanMemAllocator *memAllocatorInput, VkDeviceSize blockSize,
        VkBufferUsageFlags bufferUsageFlags,
        VkMemoryPropertyFlags memPropFlags =
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        bool mapped = false,
        const java::ArrayList<uint32_t> &sharingQueues =
            java::ArrayList<uint32_t>());
    void deinit();
    void
    setKeepLastBlockOnFree(bool state)
    {
        boolKeepLastBlock = state;
    }

    VkDeviceSize
    getBlockSize() const
    {
        return blockSize;
    }

    VulkanBufferSubAllocatorHandle subAllocate(VkDeviceSize size, uint32_t alignment = BASE_ALIGNMENT);
    void subFree(VulkanBufferSubAllocatorHandle sub);

    VulkanBufferSubAllocatorBinding
    getSubBinding(VulkanBufferSubAllocatorHandle handle)
    {
        VulkanBufferSubAllocatorBinding binding;
        binding.offset = handle.getOffset();
        binding.size = handle.getSize();
        binding.buffer = vectorBlock.get(handle.getBlockIndex()).buffer;
        binding.address =
            vectorBlock.get(handle.getBlockIndex()).address + binding.offset;

        return binding;
    }

    VulkanBufferSubAllocatorBinding
    getSubBinding(VulkanBufferSubAllocatorHandle handle, uint32_t alignment)
    {
        VulkanBufferSubAllocatorBinding binding;
        binding.offset = (handle.getOffset() + (uint64_t(alignment) - 1)) &
                         ~(uint64_t(alignment) - 1);
        binding.size = handle.getSize() - (binding.offset - handle.getOffset());
        binding.buffer = vectorBlock.get(handle.getBlockIndex()).buffer;
        binding.address =
            vectorBlock.get(handle.getBlockIndex()).address + binding.offset;

        return binding;
    }

    void *
    getSubMapping(VulkanBufferSubAllocatorHandle handle, uint32_t alignment = BASE_ALIGNMENT) const
    {
        return const_cast<java::ArrayList<VulkanBufferSubAllocatorBlock> &>(vectorBlock)
                   .get(handle.getBlockIndex())
                       .mapping +
               ((handle.getOffset() + (uint64_t(alignment) - 1)) &
                   ~(uint64_t(alignment) - 1));
    }

    uint32_t
    getSubBlockIndex(VulkanBufferSubAllocatorHandle handle) const
    {
        return handle.getBlockIndex();
    }
    VkBuffer
    getBlockBuffer(uint32_t blockIndex) const
    {
        return const_cast<java::ArrayList<VulkanBufferSubAllocatorBlock> &>(vectorBlock).get(blockIndex).buffer;
    }

    void free(bool onlyEmpty);

  protected:

    VulkanMemAllocator *memAllocator = nullptr;
    VkDevice vkDevice = VK_NULL_HANDLE;
    uint32_t uint32TMemoryTypeIndex;
    VkDeviceSize blockSize;
    VkBufferUsageFlags vkBufferUsageFlags;
    VkMemoryPropertyFlags vkMemoryPropertyFlags;
    java::ArrayList<uint32_t> vectorUint32TSharingQueueFamilyIndices;
    bool boolMapped;
    bool boolKeepLastBlock = false;

    java::ArrayList<VulkanBufferSubAllocatorBlock> vectorBlock;
    uint32_t uint32TRegularBlocks = 0;
    uint32_t uint32TFreeBlockIndex;
    VkDeviceSize vkDeviceSizeAllocatedSize;
    VkDeviceSize vkDeviceSizeUsedSize;
    java::String stringDebugName;

    uint32_t
    setIndexValue(uint32_t &index, uint32_t newValue)
    {
        uint32_t oldValue = index;
        index = newValue;
        return oldValue;
    }

    VulkanBufferSubAllocatorBlock &
    getBlock(uint32_t index)
    {
        VulkanBufferSubAllocatorBlock &block = vectorBlock.get(index);
        if (!(block.index == index)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        return block;
    }

    void freeBlock(VulkanBufferSubAllocatorBlock &block);
    VkResult allocBlock(VulkanBufferSubAllocatorBlock &block, uint32_t id, VkDeviceSize size);
};

#endif
