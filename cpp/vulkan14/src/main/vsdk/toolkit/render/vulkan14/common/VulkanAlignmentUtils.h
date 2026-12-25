#ifndef __VULKAN_ALIGNMENT_UTILS__
#define __VULKAN_ALIGNMENT_UTILS__

#include <cstddef>

class VulkanAlignmentUtils {
  public:
    template <class integral>
    static constexpr bool
    isAligned(integral x, size_t a) noexcept
    {
        return (x & (integral(a) - 1)) == 0;
    }

    template <class integral>
    static constexpr integral
    alignUp(integral x, size_t a) noexcept
    {
        return integral((x + (integral(a) - 1)) & ~integral(a - 1));
    }

    template <class integral>
    static constexpr integral
    alignDown(integral x, size_t a) noexcept
    {
        return integral(x & ~integral(a - 1));
    }
};

#endif
