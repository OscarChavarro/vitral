#ifndef INFINITE_PLANE_DISTANCE_GLSL
#define INFINITE_PLANE_DISTANCE_GLSL

#include "common/intervalArithmetic.glsl"
#include "geometry/infinitePlane.glsl"

real infinitePlaneSignedDistance(GeometryRecord g, rvec3 p)
{
    rvec4 plane = readNumbers4(g.number);
    return (dot(plane.xyz, p) + plane.w) / length(plane.xyz);
}

int infinitePlaneNearestElement(GeometryRecord g, rvec3 p)
{
    return 0;
}

real infinitePlaneField(GeometryRecord g, rvec3 p)
{
    return infinitePlaneSignedDistance(g, p);
}

rvec3 infinitePlaneFieldGradient(GeometryRecord g, rvec3 p)
{
    return normalize(readNumbers3(g.number));
}

rvec2 infinitePlaneFieldBounds(GeometryRecord g, rvec3 center, real radius, real slope)
{
    return rvec2(real(1.0), real(0));
}

// Not divided by the length of the normal: only the sign is used
rvec2 infinitePlaneEncloseField(GeometryRecord g, IntervalVector p)
{
    rvec4 plane = readNumbers4(g.number);
    return addToInterval(addIntervals(addIntervals(scaleInterval(p.x, plane.x), scaleInterval(p.y, plane.y)),
        scaleInterval(p.z, plane.z)), plane.w);
}

IntervalVector infinitePlaneEncloseGradient(GeometryRecord g, IntervalVector p)
{
    rvec3 normal = readNumbers3(g.number);
    return IntervalVector(rvec2(normal.x), rvec2(normal.y), rvec2(normal.z));
}

rvec3 infinitePlaneSampleSegment(GeometryRecord g, rvec3 o, rvec3 d, real t, real size)
{
    real slope = dot(infinitePlaneFieldGradient(g, o), d);
    return rvec3(infinitePlaneSignedDistance(g, o + t * d), slope, slope);
}

#endif
