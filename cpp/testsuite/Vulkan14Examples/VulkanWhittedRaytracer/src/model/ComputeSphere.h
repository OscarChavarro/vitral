#ifndef __COMPUTE_SPHERE__
#define __COMPUTE_SPHERE__

#include <cstdint>

/**
Sphere record of the parametric mode, GLSL `std430` struct `Sphere` of
`sphere.glsl`: the first three rows of the inverse placement of its
instance (world to local), the vitral `Sphere` radius and radius squared,
material index and hit group.
*/
class ComputeSphere {
  public:
    float inverse[12];
    float radius;
    float radiusSquared;
    int32_t material;
    int32_t hitGroup;
};

static_assert(sizeof(ComputeSphere) == 64, "ComputeSphere must match sphere.glsl");

#endif
