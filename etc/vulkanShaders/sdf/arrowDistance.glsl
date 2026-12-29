#ifndef ARROW_DISTANCE_GLSL
#define ARROW_DISTANCE_GLSL

#include "geometry/arrow.glsl"
#include "sdf/coneDistance.glsl"

// Distance to the profile of the union of the cylinder and the cone, as `Arrow`
real arrowSignedDistance(GeometryRecord g, rvec3 p)
{
    rvec4 cylinder = readNumbers4(g.number);
    rvec4 head = readNumbers4(g.number + 4);
    real tip = cylinder.z + head.z;
    rvec2 q = rvec2(length(p.xy), p.z);
    real best = distanceToSegment(q, rvec2(0), rvec2(cylinder.x, 0));
    best = min(best, distanceToSegment(q, rvec2(cylinder.x, 0), rvec2(cylinder.x, cylinder.z)));
    best = min(best, distanceToSegment(q, rvec2(cylinder.x, cylinder.z), rvec2(head.x, cylinder.z)));
    best = min(best, distanceToSegment(q, rvec2(head.x, cylinder.z), rvec2(0, tip)));
    bool isInside = (q.y > real(0) && q.y <= cylinder.z && q.x < cylinder.x) ||
        (q.y >= cylinder.z && q.y < tip && q.x < head.x * (tip - q.y) / head.z);
    return isInside ? -best : best;
}

// On a tie the head wins, as in `Arrow::doExtraInformation`
int arrowNearestElement(GeometryRecord g, rvec3 p)
{
    rvec4 cylinder = readNumbers4(g.number);
    real toCylinder;
    real toHead;
    int cylinderPart = nearestConePart(cylinder, p, toCylinder);
    int headPart = nearestConePart(readNumbers4(g.number + 4), p - rvec3(0, 0, cylinder.z), toHead);
    return toCylinder < toHead ? cylinderPart : ARROW_HEAD + headPart;
}

#endif
