#ifndef __PARAMETRIC_GEOMETRY__
#define __PARAMETRIC_GEOMETRY__

#include <cstdint>

class Geometry;

/**
vitral geometry that replaces the mesh of a scene instance in the parametric
mode: a `Sphere` (`sphere.glsl`) or an `InfinitePlane`
(`infinitePlane.glsl`), in its own local coordinates, placed in the world
by the transform of the instance (as a vitral `SimpleBody` with an
`AffinePlacement`, `simpleBody.glsl`); it takes the material and hit group
of the instance. Owned by the `Scene`.
*/
class ParametricGeometry {
  public:
    uint32_t instanceIndex{0};
    Geometry *geometry{nullptr};
};

#endif
