#ifndef __VULKAN_RANGE_ALLOCATOR__
#define __VULKAN_RANGE_ALLOCATOR__


#include "vsdk/toolkit/render/vulkan14/common/VulkanUnsignedMath.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanRangeAllocatorRange.h"
#include <cstdint>

template <uint32_t GRANULARITY = 256> class VulkanRangeAllocator {
  private:
    uint32_t totalSize;
    uint32_t usedSize;

  public:
    VulkanRangeAllocator() : totalSize(0), usedSize(0) {}
    VulkanRangeAllocator(uint32_t size) { init(size); }

    ~VulkanRangeAllocator() { deinit(); }

    static uint32_t
    alignedSize(uint32_t size)
    {
        return (size + GRANULARITY - 1) & (~(GRANULARITY - 1));
    }

    void
    init(uint32_t size)
    {
        if (!(size % GRANULARITY == 0 &&
                "managed total size must be aligned to GRANULARITY")) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }

        uint32_t pages = ((size + GRANULARITY - 1) / GRANULARITY);
        rangeInit(pages - 1);
        usedSize = 0;
        totalSize = size;
    }
    void
    deinit()
    {
        rangeDeinit();
    }

    bool
    isEmpty() const
    {
        return usedSize == 0;
    }

    bool
    subAllocate(uint32_t size, uint32_t align, uint32_t &outOffset,
        uint32_t &outAligned, uint32_t &outSize)
    {
        if (align == 0) {
            align = 1;
        }
        uint32_t alignRest = align - 1;
        uint32_t sizeReserved = size;

        bool alignIsPOT = VulkanUnsignedMath::bitCount(align) == 1;

        if (usedSize >= totalSize) {
            outSize = 0;
            outOffset = 0;
            outAligned = 0;
            return false;
        }

        if (usedSize != 0 && (alignIsPOT ? (align > GRANULARITY)
                                       : ((alignRest + size) > GRANULARITY))) {
            sizeReserved += alignRest;
        }

        uint32_t countReserved = (sizeReserved + GRANULARITY - 1) / GRANULARITY;

        uint32_t startID;
        if (createRangeID(startID, countReserved)) {
            outOffset = startID * GRANULARITY;
            outAligned = ((outOffset + alignRest) / align) * align;

            uint32_t skipFront = (outAligned - outOffset) / GRANULARITY;
            if (skipFront) {
                destroyRangeID(startID, skipFront);
                outOffset += skipFront * GRANULARITY;
                startID += skipFront;
                countReserved -= skipFront;
            }

            if (!(outOffset <= outAligned)) {
                fprintf(
                    stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
            }

            uint32_t outLast = alignedSize(outAligned + size);
            outSize = outLast - outOffset;

            uint32_t usedCount = outSize / GRANULARITY;
            if (!(usedCount <= countReserved)) {
                fprintf(
                    stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
            }

            if (usedCount < countReserved) {
                destroyRangeID(startID + usedCount, countReserved - usedCount);
            }

            if (!((outAligned + size) <= (outOffset + outSize))) {
                fprintf(
                    stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
            }

            usedSize += outSize;

            return true;
        } else {
            outSize = 0;
            outOffset = 0;
            outAligned = 0;
            return false;
        }
    }

    void
    subFree(uint32_t offset, uint32_t size)
    {
        if (!(offset % GRANULARITY == 0)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        if (!(size % GRANULARITY == 0)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }

        usedSize -= size;
        destroyRangeID(offset / GRANULARITY, size / GRANULARITY);
    }

    VulkanRangeAllocator &
    operator=(const VulkanRangeAllocator &other)
    {
        totalSize = other.totalSize;
        usedSize = other.usedSize;

        ranges = other.ranges;
        rangeCount = other.rangeCount;
        rangeCapacity = other.rangeCapacity;
        maximumId = other.maximumId;

        if (ranges) {
            ranges =
                static_cast<VulkanRangeAllocatorRange *>(::malloc(rangeCapacity * sizeof(VulkanRangeAllocatorRange)));
            memcpy(ranges, other.ranges, rangeCapacity * sizeof(VulkanRangeAllocatorRange));
        }

        return *this;
    }

    VulkanRangeAllocator(const VulkanRangeAllocator &other)
    {
        totalSize = other.totalSize;
        usedSize = other.usedSize;

        ranges = other.ranges;
        rangeCount = other.rangeCount;
        rangeCapacity = other.rangeCapacity;
        maximumId = other.maximumId;

        if (ranges) {
            ranges =
                static_cast<VulkanRangeAllocatorRange *>(::malloc(rangeCapacity * sizeof(VulkanRangeAllocatorRange)));
            if (!(ranges)) {
                fprintf(
                    stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
            }
            memcpy(ranges, other.ranges, rangeCapacity * sizeof(VulkanRangeAllocatorRange));
        }
    }

    VulkanRangeAllocator &
    operator=(VulkanRangeAllocator &&other)
    {
        totalSize = other.totalSize;
        usedSize = other.usedSize;

        ranges = other.ranges;
        rangeCount = other.rangeCount;
        rangeCapacity = other.rangeCapacity;
        maximumId = other.maximumId;

        other.ranges = nullptr;

        return *this;
    }

    VulkanRangeAllocator(VulkanRangeAllocator &&other)
    {
        totalSize = other.totalSize;
        usedSize = other.usedSize;

        ranges = other.ranges;
        rangeCount = other.rangeCount;
        rangeCapacity = other.rangeCapacity;
        maximumId = other.maximumId;

        other.ranges = nullptr;
    }

  private:

    VulkanRangeAllocatorRange *ranges = nullptr;
    uint32_t rangeCount = 0;
    uint32_t rangeCapacity = 0;
    uint32_t maximumId = 0;

  public:
    void
    rangeInit(const uint32_t max_id)
    {

        ranges = static_cast<VulkanRangeAllocatorRange *>(::malloc(sizeof(VulkanRangeAllocatorRange)));
        if (!(ranges != nullptr)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        ranges[0].first = 0;
        ranges[0].last = max_id;
        rangeCount = 1;
        rangeCapacity = 1;
        maximumId = max_id;
    }

    void
    rangeDeinit()
    {
        if (ranges) {
            ::free(ranges);
            ranges = nullptr;
        }
    }

    bool
    createRangeID(uint32_t &id, const uint32_t count)
    {
        uint32_t i = 0;
        do {
            const uint32_t range_count =
                1 + ranges[i].last - ranges[i].first;
            if (count <= range_count) {
                id = ranges[i].first;

                if (count == range_count && i + 1 < rangeCount) {
                    destroyRange(i);
                } else {
                    ranges[i].first += count;
                }
                return true;
            }
            ++i;
        } while (i < rangeCount);

        return false;
    }

    bool
    destroyRangeID(const uint32_t id, const uint32_t count)
    {
        const uint32_t end_id = id + count;

        if (!(end_id <= maximumId + 1)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }

        uint32_t i0 = 0;
        uint32_t i1 = rangeCount - 1;

        for (;;) {
            const uint32_t i = (i0 + i1) / 2;

            if (id < ranges[i].first) {

                if (end_id >= ranges[i].first) {
                    if (end_id != ranges[i].first)
                        return false;

                    if (i > i0 && id - 1 == ranges[i - 1].last) {

                        ranges[i - 1].last = ranges[i].last;
                        destroyRange(i);
                    } else {

                        ranges[i].first = id;
                    }
                    return true;
                } else {

                    if (i != i0) {

                        i1 = i - 1;
                    } else {

                        insertRange(i);
                        ranges[i].first = id;
                        ranges[i].last = end_id - 1;
                        return true;
                    }
                }
            } else if (id > ranges[i].last) {

                if (id - 1 == ranges[i].last) {

                    if (i < i1 && end_id == ranges[i + 1].first) {

                        ranges[i].last = ranges[i + 1].last;
                        destroyRange(i + 1);
                    } else {

                        ranges[i].last += count;
                    }
                    return true;
                } else {

                    if (i != i1) {

                        i0 = i + 1;
                    } else {

                        insertRange(i + 1);
                        ranges[i + 1].first = id;
                        ranges[i + 1].last = end_id - 1;
                        return true;
                    }
                }
            } else {

                return false;
            }
        }
    }

    void
    insertRange(const uint32_t index)
    {
        if (rangeCount >= rangeCapacity) {
            rangeCapacity += rangeCapacity;
            ranges = (VulkanRangeAllocatorRange *)realloc(ranges, rangeCapacity * sizeof(VulkanRangeAllocatorRange));
            if (!(ranges)) {
                fprintf(
                    stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
            }
        }

        ::memmove(ranges + index + 1, ranges + index,
            (rangeCount - index) * sizeof(VulkanRangeAllocatorRange));
        ++rangeCount;
    }

    void
    destroyRange(const uint32_t index)
    {
        --rangeCount;
        ::memmove(ranges + index, ranges + index + 1,
            (rangeCount - index) * sizeof(VulkanRangeAllocatorRange));
    }
};

#endif
