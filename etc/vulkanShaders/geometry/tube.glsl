#ifndef TUBE_GLSL
#define TUBE_GLSL

#include "geometry/cone.glsl"

// `Tube`: the solid between two cylinders over +Z, with its base at z = 0; a
// washer, without interior, when its height is 0.
// numbers: internal radius, external radius, height
// element: CONE_BOTTOM, CONE_TOP, CONE_SIDE (the external cylinder) or
//     TUBE_INTERNAL

const int TUBE_INTERNAL = 4;

// Intervals of the line p + t d inside the tube, at most two; returns how many
int tubeIntervals(rvec3 tube, rvec3 p, rvec3 d, out AxialInterval first, out AxialInterval second)
{
    bool crosses = coneInterval(rvec4(tube.y, 0, tube.z, tube.y), p, d, first);
    second = first;
    if ( !crosses || first.start == first.end ) return 0;
    real start;
    real end;
    if ( tube.x == real(0) || !coneSideInterval(tube.x, real(0), p, d, start, end) || start == end ||
         end <= first.start || start >= first.end ) return 1;
    bool before = start > first.start;
    bool after = end < first.end;
    second.start = end;
    second.startPart = TUBE_INTERNAL;
    first.end = start;
    first.endPart = TUBE_INTERNAL;
    if ( !before ) first = second;
    return (before ? 1 : 0) + (after ? 1 : 0);
}

bool tubeFirstHit(rvec3 tube, rvec3 o, rvec3 d, real tMin, real tMax, out real t, out int part)
{
    t = real(0);
    part = d.z < real(0) ? CONE_TOP : CONE_BOTTOM;
    if ( tube.z == real(0) ) {
        if ( d.z == real(0) ) return false;
        t = -o.z / d.z;
        real rho = length(o.xy + t * d.xy);
        return t > tMin && t < tMax && rho >= tube.x && rho <= tube.y;
    }
    real shift = coneShift(tube.z, o, d);
    AxialInterval inside;
    AxialInterval second;
    int count = tubeIntervals(tube, o + shift * d, d, inside, second);
    for ( int i = 0; i < count; i++ ) {
        t = shift + inside.start;
        part = inside.startPart;
        if ( t > tMin ) return t < tMax;
        t = shift + inside.end;
        part = inside.endPart;
        if ( t > tMin ) return t < tMax;
        inside = second;
    }
    return false;
}

bool tubeIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    real t;
    int part;
    if ( !tubeFirstHit(readNumbers3(g.number), o, d, tMin, tMax, t, part) ) return false;
    hit.t = t;
    hit.element = part;
    return true;
}

bool tubeIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    real t;
    int part;
    return tubeFirstHit(readNumbers3(g.number), o, d, tMin, tMax, t, part);
}

bool tubeCollectCrossings(GeometryRecord g, rvec3 o, rvec3 d, real tMin)
{
    rvec3 tube = readNumbers3(g.number);
    if ( tube.z == real(0) ) return false;
    real shift = coneShift(tube.z, o, d);
    AxialInterval inside;
    AxialInterval second;
    int count = tubeIntervals(tube, o + shift * d, d, inside, second);
    bool startsInside = false;
    for ( int i = 0; i < count; i++ ) {
        real start = shift + inside.start;
        real end = shift + inside.end;
        if ( start >= tMin ) addCrossing(start, inside.startPart, true);
        if ( end >= tMin ) addCrossing(end, inside.endPart, false);
        startsInside = startsInside || (start < tMin && end >= tMin);
        inside = second;
    }
    return startsInside;
}

int tubeClassify(GeometryRecord g, rvec3 p)
{
    rvec3 tube = readNumbers3(g.number);
    real rho = length(p.xy);
    real outside = max(rho - tube.y, max(-p.z, p.z - tube.z));
    return classifySign(tube.x > real(0) ? max(outside, tube.x - rho) : outside);
}

void tubeSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    rvec3 tube = readNumbers3(g.number);
    rvec3 p = o + hit.t * d;
    real rho = length(p.xy);
    rvec2 radial = rho > real(0) ? p.xy / rho : rvec2(1, 0);
    bool isDisk = hit.element == CONE_BOTTOM || hit.element == CONE_TOP;
    detail.normal = isDisk ? rvec3(0, 0, hit.element == CONE_TOP ? 1 : -1) :
        rvec3(hit.element == TUBE_INTERNAL ? -radial : radial, 0);
    detail.tangent = rvec3(-radial.y, radial.x, 0);
    real turns = ratan2(p.y, p.x) / (real(2.0) * REAL_PI);
    detail.u = turns < real(0) ? turns + real(1.0) : turns;
    detail.v = isDisk ? (rho - tube.x) / (tube.y - tube.x) : p.z / tube.z;
}

#endif
