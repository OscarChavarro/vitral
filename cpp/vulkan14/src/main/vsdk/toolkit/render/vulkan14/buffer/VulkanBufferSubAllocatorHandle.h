#ifndef __VULKAN_BUFFER_SUB_ALLOCATOR_HANDLE__
#define __VULKAN_BUFFER_SUB_ALLOCATOR_HANDLE__

#include <cstdint>
#include <cstdio>

class VulkanBufferSubAllocatorHandle {
    friend class VulkanBufferSubAllocator;

  private:
    static const uint32_t BLOCKBITS = 26;
    static const uint32_t BASE_ALIGNMENT = 16;

    static bool
    needsDedicated(uint64_t size, uint64_t alignment)
    {
        return ((size + (alignment > 16 ? alignment : 0)) >=
                (uint64_t((1 << BLOCKBITS)) * uint64_t(BASE_ALIGNMENT)));
    }

    union {
        class {
          public:
            uint64_t blockIndex : 11;
            uint64_t offset : BLOCKBITS;
            uint64_t size : BLOCKBITS;
            uint64_t dedicated : 1;
        };
        uint64_t raw;
    };

    uint64_t
    getOffset() const
    {
        return dedicated == 1 ? 0 : offset * uint64_t(BASE_ALIGNMENT);
    }
    uint64_t
    getSize() const
    {
        return dedicated == 1 ? offset + (size << BLOCKBITS)
                              : size * uint64_t(BASE_ALIGNMENT);
    }
    uint32_t
    getBlockIndex() const
    {
        return uint32_t(blockIndex);
    }
    bool
    isDedicated() const
    {
        return dedicated == 1;
    }

    bool
    setup(
        uint32_t blockIndex_, uint64_t offset_, uint64_t size_, bool dedicated_)
    {
        const uint64_t blockBitsMask = ((1ULL << BLOCKBITS) - 1);
        if (!((blockIndex_ & ~((1ULL << 11) - 1)) == 0)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        blockIndex = blockIndex_ & ((1ULL << 11) - 1);
        if (dedicated_) {
            dedicated = 1;
            offset = size_ & blockBitsMask;
            size = (size_ >> BLOCKBITS) & blockBitsMask;
        } else {
            dedicated = 0;
            offset = (offset_ / uint64_t(BASE_ALIGNMENT)) & blockBitsMask;
            size = (size_ / uint64_t(BASE_ALIGNMENT)) & blockBitsMask;
        }

        return (getBlockIndex() == blockIndex_ && getOffset() == offset_ &&
                getSize() == size_);
    }

  public:
    VulkanBufferSubAllocatorHandle() { raw = ~uint64_t(0); }

    bool
    isValid() const
    {
        return raw != ~uint64_t(0);
    }
    bool
    isEqual(const VulkanBufferSubAllocatorHandle &other) const
    {
        return blockIndex == other.blockIndex && offset == other.offset &&
               dedicated == other.dedicated && size == other.size;
    }

    explicit operator bool() const { return isValid(); }

    friend bool
    operator==(const VulkanBufferSubAllocatorHandle &lhs,
        const VulkanBufferSubAllocatorHandle &rhs)
    {
        return rhs.isEqual(lhs);
    }
};

#endif
