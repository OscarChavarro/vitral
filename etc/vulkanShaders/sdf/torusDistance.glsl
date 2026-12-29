#ifndef TORUS_DISTANCE_GLSL
#define TORUS_DISTANCE_GLSL

#include "geometry/torus.glsl"

real torusSignedDistance(GeometryRecord g, rvec3 p)
{
    return length(rvec2(length(p.xy) - numbers[g.number], p.z)) - numbers[g.number + 1];
}

int torusNearestElement(GeometryRecord g, rvec3 p)
{
    return 0;
}

#endif
