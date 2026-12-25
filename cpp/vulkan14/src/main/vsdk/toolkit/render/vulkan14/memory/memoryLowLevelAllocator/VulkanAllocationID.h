#ifndef __VULKAN_ALLOCATION_ID__
#define __VULKAN_ALLOCATION_ID__

#include <cstdint>


class VulkanAllocationID {
  public:
    static const uint32_t INVALID_INDEX = ~0U;

    friend class VulkanDeviceMemoryAllocator;

  private:
    uint32_t index = INVALID_INDEX;
    uint32_t generation = 0;

    void
    invalidate()
    {
        index = INVALID_INDEX;
    }
    uint32_t
    instantiate(uint32_t newIndex)
    {
        uint32_t oldIndex = index;
        index = newIndex;
        generation++;
        return oldIndex;
    }

  public:
    bool
    isValid() const
    {
        return index != INVALID_INDEX;
    }
    bool
    isEqual(const VulkanAllocationID &other) const
    {
        return index == other.index && generation == other.generation;
    }
    operator bool() const { return isValid(); }

    friend bool
    operator==(const VulkanAllocationID &lhs, const VulkanAllocationID &rhs)
    {
        return rhs.isEqual(lhs);
    }
};

#endif
