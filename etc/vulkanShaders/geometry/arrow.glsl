#ifndef ARROW_GLSL
#define ARROW_GLSL

#include "geometry/cone.glsl"

// `Arrow`: a cylinder with its base at z = 0 and a cone over it.
// numbers: the cylinder and then the cone, as those of `cone.glsl`; the base
//     of the cone is at the height of the cylinder
// element: the part of the cylinder, or ARROW_HEAD plus the part of the cone
//
// The class is a surface: it does not classify rays nor points.

const int ARROW_HEAD = 4;

bool arrowIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    rvec4 cylinder = readNumbers4(g.number);
    real t;
    int part;
    bool found = coneFirstHit(cylinder, CONE_CLOSED, o, d, tMin, tMax, t, part);
    if ( found ) {
        hit.t = t;
        hit.element = part;
    }
    if ( !coneFirstHit(readNumbers4(g.number + 4), CONE_CLOSED, o - rvec3(0, 0, cylinder.z), d,
             tMin, tMax, t, part) ) return found;
    // The top of the cylinder and the base of the cone are on one plane, where
    // the cone wins: the rounding of both distances may not choose
    bool isShared = found && hit.element == CONE_TOP && part == CONE_BOTTOM;
    if ( found && !isShared && hit.t < t ) return true;
    hit.t = t;
    hit.element = ARROW_HEAD + part;
    return true;
}

bool arrowIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    rvec4 cylinder = readNumbers4(g.number);
    real t;
    int part;
    return coneFirstHit(cylinder, CONE_CLOSED, o, d, tMin, tMax, t, part) ||
        coneFirstHit(readNumbers4(g.number + 4), CONE_CLOSED, o - rvec3(0, 0, cylinder.z), d,
            tMin, tMax, t, part);
}

void arrowSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    // As `Cone`: no tangent nor texture coordinates
    bool isHead = hit.element > ARROW_HEAD;
    detail.normal = coneNormal(readNumbers4(isHead ? g.number + 4 : g.number),
        isHead ? hit.element - ARROW_HEAD : hit.element, o + hit.t * d);
}

#endif
