#ifndef __VULKAN_COMPUTE_INSTANCE__
#define __VULKAN_COMPUTE_INSTANCE__

#include <cstdint>

/**
Instance record of `VulkanComputeAccelerationStructure`, 112 bytes, laid out
as the GLSL `std430` struct `CasInstance` of
`computeAccelerationStructure.glsl`:

```
struct CasInstance {
    vec4 objectToWorld[3];  // rows of the 3x4 object to world matrix
    vec4 worldToObject[3];  // rows of its inverse
    ivec4 data;             // blasRoot, customIndex, sbtRecordOffset, mask
};
```

The fields mirror `VulkanTlasInstance` (`gl_InstanceCustomIndexEXT`, hit
group offset, cull mask); `blasRoot` is the root node of the instanced
mesh in the shared node buffer.
*/
class VulkanComputeInstance {
  public:
    float objectToWorld[12];
    float worldToObject[12];
    int32_t blasRoot;
    int32_t customIndex;
    int32_t sbtRecordOffset;
    int32_t mask;
};

#endif
