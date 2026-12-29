#ifndef CONE_DISTANCE_GLSL
#define CONE_DISTANCE_GLSL

#include "geometry/cone.glsl"
#include "sdf/planarDistance.glsl"

// Distance to the profile of a closed cone, on the plane of the axis and the
// point ([HART1996a], appendix D, as `Cone`).
// Only the closed cones are solids: the scene has no other ones here.
real coneSignedDistance(GeometryRecord g, rvec3 p)
{
    rvec4 cone = readNumbers4(g.number);
    rvec2 q = rvec2(length(p.xy), p.z);
    real best = distanceToSegment(q, rvec2(cone.x, 0), rvec2(cone.w, cone.z));
    if ( cone.x > real(0) ) best = min(best, distanceToSegment(q, rvec2(0), rvec2(cone.x, 0)));
    if ( cone.w > real(0) ) best = min(best, distanceToSegment(q, rvec2(0, cone.z), rvec2(cone.w, cone.z)));
    bool isInside = q.y > real(0) && q.y < cone.z && q.x < cone.x + cone.y * q.y;
    return isInside ? -best : best;
}

// `Cone::nearestPart`, where the discs win the ties; it gives in `nearest` its
// measure, that is zero in the surface
int nearestConePart(rvec4 cone, rvec3 p, out real nearest)
{
    real rho = length(p.xy);
    real bottom = cone.x > real(0) ? abs(p.z) + max(real(0), rho - cone.x) : REAL_MAX;
    real top = cone.w > real(0) ? abs(p.z - cone.z) + max(real(0), rho - cone.w) : REAL_MAX;
    real side = abs(rho - (cone.x + cone.y * p.z)) / sqrt(real(1.0) + cone.y * cone.y) +
        max(real(0), max(-p.z, p.z - cone.z));
    nearest = min(side, min(bottom, top));
    if ( bottom < REAL_MAX && bottom <= nearest ) return CONE_BOTTOM;
    return top < REAL_MAX && top <= nearest ? CONE_TOP : CONE_SIDE;
}

int coneNearestElement(GeometryRecord g, rvec3 p)
{
    real nearest;
    return nearestConePart(readNumbers4(g.number), p, nearest);
}

#endif
