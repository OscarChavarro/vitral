#ifndef SPHERE_GLSL
#define SPHERE_GLSL

#include "geometry/geometryTables.glsl"

// `Sphere`: centered at the origin.
// numbers: radius

// Distances of the two crossings of the line; false when it misses.
// The chord is measured from the point of the line that is nearest to the
// center, which keeps the digits that o.o - r^2 loses for a far origin.
bool sphereRoots(real radius, rvec3 o, rvec3 d, out real near, out real far)
{
    real closest = -dot(o, d);
    rvec3 offset = o + closest * d;
    real chordSquared = radius * radius - dot(offset, offset);
    near = real(0);
    far = real(0);
    if ( chordSquared < real(0) ) return false;
    real halfChord = sqrt(chordSquared);
    near = closest - halfChord;
    far = closest + halfChord;
    return true;
}

bool sphereIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    real near;
    real far;
    if ( !sphereRoots(numbers[g.number], o, d, near, far) ) return false;
    real t = near > tMin ? near : far;
    if ( !(t > tMin && t < tMax) ) return false;
    hit.t = t;
    hit.element = 0;
    return true;
}

bool sphereIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    real near;
    real far;
    if ( !sphereRoots(numbers[g.number], o, d, near, far) ) return false;
    return (near > tMin && near < tMax) || (far > tMin && far < tMax);
}

bool sphereCollectCrossings(GeometryRecord g, rvec3 o, rvec3 d, real tMin)
{
    real near;
    real far;
    // A tangent does not change the membership
    if ( !sphereRoots(numbers[g.number], o, d, near, far) || near == far ) return false;
    if ( near >= tMin ) addCrossing(near, 0, true);
    if ( far >= tMin ) addCrossing(far, 0, false);
    return near < tMin && far >= tMin;
}

int sphereClassify(GeometryRecord g, rvec3 p)
{
    real radius = numbers[g.number];
    return classifySign(dot(p, p) - radius * radius);
}

void sphereSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    rvec3 n = normalize(o + hit.t * d);
    detail.normal = n;
    // Longitude from +X, in [0.25, 1.25] turns; the poles have none
    real turns = ratan2(n.y, n.x) / (real(2.0) * REAL_PI);
    bool towardsX = n.x > real(0) || (n.x == real(0) && n.y > real(0));
    detail.u = towardsX || turns < real(0) ? turns + real(1.0) : turns;
    detail.v = real(1.0) - racos(n.z) / REAL_PI;
    real planar = sqrt(n.x * n.x + n.y * n.y);
    detail.tangent = planar > real(0) ? rvec3(-n.y / planar, n.x / planar, real(0)) : rvec3(0);
}

#endif
