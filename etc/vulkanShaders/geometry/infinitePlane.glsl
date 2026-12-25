#ifndef INFINITE_PLANE_GLSL
#define INFINITE_PLANE_GLSL

#include "geometry/geometryTables.glsl"

// `InfinitePlane` and `PlanarHalfSpace` (the solid on the side where
// a x + b y + c z + d < 0).
// numbers: a, b, c, d

bool infinitePlaneDepth(GeometryRecord g, rvec3 o, rvec3 d, out real t, out real slope)
{
    rvec4 plane = readNumbers4(g.number);
    slope = dot(plane.xyz, d);
    t = real(0);
    if ( slope == real(0) ) return false;
    t = -(dot(plane.xyz, o) + plane.w) / slope;
    return true;
}

bool infinitePlaneIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    real t;
    real slope;
    if ( !infinitePlaneDepth(g, o, d, t, slope) || !(t > tMin && t < tMax) ) return false;
    hit.t = t;
    hit.element = 0;
    return true;
}

bool infinitePlaneIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    real t;
    real slope;
    return infinitePlaneDepth(g, o, d, t, slope) && t > tMin && t < tMax;
}

int infinitePlaneClassify(GeometryRecord g, rvec3 p)
{
    rvec4 plane = readNumbers4(g.number);
    return classifySign(dot(plane.xyz, p) + plane.w);
}

bool infinitePlaneCollectCrossings(GeometryRecord g, rvec3 o, rvec3 d, real tMin)
{
    real t;
    real slope;
    if ( !infinitePlaneDepth(g, o, d, t, slope) ) {
        return infinitePlaneClassify(g, o) == CLASSIFY_INSIDE;
    }
    bool insideBefore = slope > real(0);
    if ( t < tMin ) return !insideBefore;
    addCrossing(t, 0, !insideBefore);
    return insideBefore;
}

void infinitePlaneSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    detail.normal = normalize(readNumbers3(g.number));
}

#endif
