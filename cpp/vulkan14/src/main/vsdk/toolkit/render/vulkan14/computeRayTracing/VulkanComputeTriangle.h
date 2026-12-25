#ifndef __VULKAN_COMPUTE_TRIANGLE__
#define __VULKAN_COMPUTE_TRIANGLE__

#include <cstdint>

/**
Triangle record of `VulkanComputeAccelerationStructure`, 48 bytes, laid out
as the GLSL `std430` struct `CasTriangle` of
`computeAccelerationStructure.glsl`: first vertex and the two edges from it
(Moller-Trumbore test), in object space, plus the index of the triangle in
the mesh as given by the application (`gl_PrimitiveID` of the hardware
path), which survives the reordering of the build.
*/
class VulkanComputeTriangle {
  public:
    float vertex[3];
    int32_t primitiveId;
    float edge1[3];
    int32_t reserved0;
    float edge2[3];
    int32_t reserved1;
};

#endif
