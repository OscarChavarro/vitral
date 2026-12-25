#ifndef __VULKAN_BVH_NODE__
#define __VULKAN_BVH_NODE__

#include <cstdint>

/**
One node of a flat binary tree (`doc/flatBinaryTreeContract.md` of vitral)
in single precision, 32 bytes, laid out as the GLSL `std430` struct
`CasNode` of `computeAccelerationStructure.glsl`:

```
struct CasNode { vec3 lo; int leftOrFirst; vec3 hi; int count; };
```

- inner node (`count == 0`): children at `leftOrFirst` and `leftOrFirst + 1`;
- leaf (`count > 0`): primitives `leftOrFirst` .. `leftOrFirst + count - 1`.

It is the device copy of one node of a `BinnedSahHierarchy` (vitral base,
double precision, stored as flat arrays: `getNodeBounds`, `getLeftOrFirst`,
`getCount`), the only builder: `VulkanComputeAccelerationStructure::flatten`
converts the boxes rounding outward, so the float box always encloses the
double one, and rebases the indices when it concatenates several
hierarchies in one buffer.
*/
class VulkanBvhNode {
  public:
    float minimum[3];
    int32_t leftOrFirst;
    float maximum[3];
    int32_t count;
};

#endif
