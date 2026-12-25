#ifndef __SOLID_IN_CSG__
#define __SOLID_IN_CSG__

class Geometry;

/** Constructive solids of a geometry and a sphere, for the tests of the solids */
class SolidInCsg {
  public:
    /**
    `GeometryDifference::checkBody` of every operation with both evaluators,
    and of the sphere minus the geometry.
    @param geometry it is deleted at the end
    @param flags those of `GeometryDifference`
    */
    static void check(const char *name, Geometry *geometry, int flags = 0,
        double allowedFraction = 0.01);
};

#endif
