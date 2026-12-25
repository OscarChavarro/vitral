#ifndef __VULKAN_UNSIGNED_MATH__
#define __VULKAN_UNSIGNED_MATH__

#include <cstdint>

/**
Minimum, maximum, clamp and bit counting over the unsigned sizes used by
Vulkan (`uint32_t` counts and `VkDeviceSize` byte sizes). `java::Math` only
offers the signed Java types, which would make these calls ambiguous.
*/
class VulkanUnsignedMath {
  public:
    static uint32_t
    min(uint32_t a, uint32_t b)
    {
        return a < b ? a : b;
    }

    static uint32_t
    max(uint32_t a, uint32_t b)
    {
        return a > b ? a : b;
    }

    static uint64_t
    min(uint64_t a, uint64_t b)
    {
        return a < b ? a : b;
    }

    static uint64_t
    max(uint64_t a, uint64_t b)
    {
        return a > b ? a : b;
    }

    static uint32_t
    clamp(uint32_t value, uint32_t low, uint32_t high)
    {
        return value < low ? low : (value > high ? high : value);
    }

    /** Number of bits set in `value` (portable `popcount`) */
    static uint32_t
    bitCount(uint32_t value)
    {
        uint32_t count = 0;
        while (value != 0) {
            value &= value - 1;
            count++;
        }
        return count;
    }

    /** floor(log2(value)) for value > 0, 0 for value == 0 */
    static uint32_t
    floorLog2(uint32_t value)
    {
        uint32_t result = 0;
        while (value > 1) {
            value >>= 1;
            result++;
        }
        return result;
    }
};

#endif
