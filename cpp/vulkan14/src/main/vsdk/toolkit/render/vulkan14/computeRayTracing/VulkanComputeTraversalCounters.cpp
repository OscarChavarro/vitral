#include <cstdio>

#include "vsdk/toolkit/render/vulkan14/computeRayTracing/VulkanComputeTraversalCounters.h"

const int VulkanComputeTraversalCounters::COUNTER_COUNT;

VulkanComputeTraversalCounters::VulkanComputeTraversalCounters()
{
    clear();
}

void
VulkanComputeTraversalCounters::clear()
{
    for (int i = 0; i < 2 * COUNTER_COUNT; i++) {
        words[i] = 0;
    }
}

uint64_t
VulkanComputeTraversalCounters::get(Counter counter) const
{
    const int i = static_cast<int>(counter);
    return (static_cast<uint64_t>(words[2 * i + 1]) << 32) |
        static_cast<uint64_t>(words[2 * i]);
}

void
VulkanComputeTraversalCounters::print() const
{
    printf("GPU traversal counters:\n");
    printf("  Instance level: %llu traversals, %llu node visits, %llu entry "
           "tests\n",
        static_cast<unsigned long long>(get(INSTANCE_TRAVERSALS)),
        static_cast<unsigned long long>(get(INSTANCE_NODE_VISITS)),
        static_cast<unsigned long long>(get(INSTANCE_ENTRY_TESTS)));
    printf("  Primitive level: %llu traversals, %llu node visits, %llu "
           "primitive tests\n",
        static_cast<unsigned long long>(get(PRIMITIVE_TRAVERSALS)),
        static_cast<unsigned long long>(get(PRIMITIVE_NODE_VISITS)),
        static_cast<unsigned long long>(get(PRIMITIVE_TESTS)));
}
