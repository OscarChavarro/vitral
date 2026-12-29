#ifndef PLANAR_DISTANCE_GLSL
#define PLANAR_DISTANCE_GLSL

#include "common/real.glsl"

// Distances on a plane, as `PlanarDistance`, for the solids that are the
// extrusion or the revolution of a planar figure ([REIN2011], section 3.3)

real distanceToSegment(rvec2 p, rvec2 a, rvec2 b)
{
    rvec2 edge = b - a;
    real squared = dot(edge, edge);
    real s = squared > real(0) ? clamp(dot(p - a, edge) / squared, real(0), real(1.0)) : real(0);
    return length(p - a - s * edge);
}

// Of the figure with that distance on the plane z = 0, swept until `height`
real sweptDistance(real planar, real z, real height)
{
    real axial = abs(z - real(0.5) * height) - real(0.5) * height;
    return planar > real(0) && axial > real(0) ? length(rvec2(planar, axial)) : max(planar, axial);
}

#endif
