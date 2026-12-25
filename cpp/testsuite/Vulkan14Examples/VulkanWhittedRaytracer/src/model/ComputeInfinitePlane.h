#ifndef __COMPUTE_INFINITE_PLANE__
#define __COMPUTE_INFINITE_PLANE__

#include <cstdint>

/**
Infinite plane record of the parametric mode, GLSL `std430` struct
`InfinitePlane` of `infinitePlane.glsl`: the first three rows of the
inverse placement of its instance (world to local), the vitral
`InfinitePlane` coefficients a x + b y + c z + d = 0, material index and
hit group.
*/
class ComputeInfinitePlane {
  public:
    float inverse[12];
    float coefficientA;
    float coefficientB;
    float coefficientC;
    float coefficientD;
    int32_t material;
    int32_t hitGroup;
    int32_t unused[2];
};

static_assert(sizeof(ComputeInfinitePlane) == 80,
    "ComputeInfinitePlane must match infinitePlane.glsl");

#endif
