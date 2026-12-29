#ifndef TUBE_DISTANCE_GLSL
#define TUBE_DISTANCE_GLSL

#include "geometry/tube.glsl"
#include "sdf/planarDistance.glsl"

real tubeSignedDistance(GeometryRecord g, rvec3 p)
{
    rvec3 tube = readNumbers3(g.number);
    real rho = length(p.xy);
    real ring = tube.x > real(0) ? max(tube.x - rho, rho - tube.y) : rho - tube.y;
    return sweptDistance(ring, p.z, tube.z);
}

int tubeNearestElement(GeometryRecord g, rvec3 p)
{
    rvec3 tube = readNumbers3(g.number);
    real rho = length(p.xy);
    real best = abs(rho - tube.y);
    int part = CONE_SIDE;
    if ( tube.x > real(0) && abs(rho - tube.x) < best ) {
        best = abs(rho - tube.x);
        part = TUBE_INTERNAL;
    }
    if ( abs(p.z) < best ) {
        best = abs(p.z);
        part = CONE_BOTTOM;
    }
    return abs(p.z - tube.z) < best ? CONE_TOP : part;
}

#endif
