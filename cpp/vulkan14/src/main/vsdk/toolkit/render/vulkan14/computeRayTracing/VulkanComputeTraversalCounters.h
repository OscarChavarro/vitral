#ifndef __VULKAN_COMPUTE_TRAVERSAL_COUNTERS__
#define __VULKAN_COMPUTE_TRAVERSAL_COUNTERS__

#include <cstdint>

/**
Traversal counters of `computeAccelerationStructure.glsl`, the GPU
counterpart of the acceleration structure counters of vitral
`RaytraceStatistics` (same quantities, same meaning, see section 7 of
vitral `doc/flatBinaryTreeContract.md`):

| Counter | Level | Meaning |
|---|---|---|
| `INSTANCE_TRAVERSALS` | top | `casTraverse` calls (closest and any hit rays) |
| `INSTANCE_NODE_VISITS` | top | top level nodes whose box was entered |
| `INSTANCE_ENTRY_TESTS` | top | instances that passed the cull mask and were traversed |
| `PRIMITIVE_TRAVERSALS` | bottom | `casTraverseBlas` calls |
| `PRIMITIVE_NODE_VISITS` | bottom | bottom level nodes popped and not skipped |
| `PRIMITIVE_TESTS` | bottom | ray / triangle tests |

Device layout (`std430`, `CasCounters`): one `uvec2` per counter, low and
high 32 bits; the shader carries into the high word when the low one wraps,
so the totals are 64 bit without `GL_ARB_gpu_shader_int64`.
*/
class VulkanComputeTraversalCounters {
  public:
    enum Counter {
        INSTANCE_TRAVERSALS = 0,
        INSTANCE_NODE_VISITS = 1,
        INSTANCE_ENTRY_TESTS = 2,
        PRIMITIVE_TRAVERSALS = 3,
        PRIMITIVE_NODE_VISITS = 4,
        PRIMITIVE_TESTS = 5
    };
    static const int COUNTER_COUNT = 6;

    /** Low, high word of each counter */
    uint32_t words[2 * COUNTER_COUNT];

    VulkanComputeTraversalCounters();
    void clear();
    uint64_t get(Counter counter) const;
    /** Two lines, in the wording of `RaytraceStatistics::printSummary` */
    void print() const;
};

#endif
