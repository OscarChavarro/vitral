#ifndef CONE_GLSL
#define CONE_GLSL

#include "geometry/geometryTables.glsl"

// `Cone`: cone, truncated cone or cylinder over +Z, with its base at z = 0.
// numbers: radius at the base, change of the radius per unit of z, height,
//     radius at the top
// integers: parts that are present, as the bits 1 << (CONE_SIDE,
//     CONE_BOTTOM, CONE_TOP); the disks of radius 0 count as present, so a
//     closed cone has the three
// element: the part
//
// An open cone is part of the surface of the closed one, so a line meets it
// at the ends of its interval inside the closed cone, the ones that are on a
// part that is present. The rims have no gaps, whatever the rounding.

const int CONE_SIDE = 1;
const int CONE_BOTTOM = 2;
const int CONE_TOP = 3;
const int CONE_CLOSED = 14;

struct AxialInterval {
    real start;
    real end;
    int startPart;
    int endPart;
};

// Distance to the point of the line that is nearest to the middle of the
// axis. The equations are solved from there, without the digits that the
// distance of a far origin takes.
real coneShift(real height, rvec3 o, rvec3 d)
{
    return real(0.5) * height * d.z - dot(o, d);
}

// Part of the line p + t d inside the nappe x^2 + y^2 <= r(z)^2, r(z) >= 0,
// r(z) = radius + slope z:
//   a t^2 + 2 b t + c <= 0
bool coneSideInterval(real radius, real slope, rvec3 p, rvec3 d, out real start, out real end)
{
    start = -REAL_MAX;
    end = REAL_MAX;
    real r = radius + slope * p.z;
    real change = slope * d.z;
    real rho = length(p.xy);
    real a = dot(d.xy, d.xy) - change * change;
    real b = dot(d.xy, p.xy) - change * r;
    real c = (rho - r) * (rho + r);
    if ( a == real(0) ) {
        if ( b == real(0) ) return c <= real(0);
        real t = -c / (real(2.0) * b);
        if ( b > real(0) ) end = t;
        else start = t;
        return true;
    }
    // b^2 - a c, by the identity of Lagrange: exact for a tangent
    rvec2 m = r * d.xy - change * p.xy;
    real n = p.x * d.y - p.y * d.x;
    real discriminant = dot(m, m) - n * n;
    if ( discriminant < real(0) ) {
        if ( a > real(0) ) return false;
        discriminant = real(0);
    }
    real root = sqrt(discriminant);
    real q = b > real(0) ? -b - root : root - b;
    real t0 = q / a;
    real t1 = q != real(0) ? c / q : t0;
    if ( a > real(0) ) {
        start = min(t0, t1);
        end = max(t0, t1);
    }
    // Steeper than the side: past the root on the nappe of positive radius
    else if ( change > real(0) ) start = max(t0, t1);
    else end = min(t0, t1);
    return true;
}

// Interval of the line p + t d inside the closed cone
bool coneInterval(rvec4 cone, rvec3 p, rvec3 d, out AxialInterval inside)
{
    inside.start = -REAL_MAX;
    inside.end = REAL_MAX;
    inside.startPart = CONE_SIDE;
    inside.endPart = CONE_SIDE;
    if ( d.z == real(0) ) {
        if ( p.z < real(0) || p.z > cone.z ) return false;
    }
    else {
        real bottom = -p.z / d.z;
        real top = (cone.z - p.z) / d.z;
        // A disk of radius 0 is the apex, a point of the side
        int bottomPart = cone.x > real(0) ? CONE_BOTTOM : CONE_SIDE;
        int topPart = cone.w > real(0) ? CONE_TOP : CONE_SIDE;
        bool upwards = d.z > real(0);
        inside.start = upwards ? bottom : top;
        inside.end = upwards ? top : bottom;
        inside.startPart = upwards ? bottomPart : topPart;
        inside.endPart = upwards ? topPart : bottomPart;
    }
    real start;
    real end;
    if ( !coneSideInterval(cone.x, cone.y, p, d, start, end) ) return false;
    if ( start > inside.start ) {
        inside.start = start;
        inside.startPart = CONE_SIDE;
    }
    if ( end < inside.end ) {
        inside.end = end;
        inside.endPart = CONE_SIDE;
    }
    return inside.start <= inside.end;
}

bool coneFirstHit(rvec4 cone, int parts, rvec3 o, rvec3 d, real tMin, real tMax, out real t, out int part)
{
    real shift = coneShift(cone.z, o, d);
    AxialInterval inside;
    t = real(0);
    part = CONE_SIDE;
    if ( !coneInterval(cone, o + shift * d, d, inside) ) return false;
    t = shift + inside.start;
    part = inside.startPart;
    if ( t > tMin && (parts & (1 << part)) != 0 ) return t < tMax;
    t = shift + inside.end;
    part = inside.endPart;
    return t > tMin && t < tMax && (parts & (1 << part)) != 0;
}

rvec3 coneNormal(rvec4 cone, int part, rvec3 p)
{
    if ( part == CONE_BOTTOM ) return rvec3(0, 0, -1);
    if ( part == CONE_TOP ) return rvec3(0, 0, 1);
    real rho = length(p.xy);
    if ( rho == real(0) ) return rvec3(0); // The apex has no normal
    return normalize(rvec3(p.xy / rho, -cone.y));
}

bool coneIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    real t;
    int part;
    if ( !coneFirstHit(readNumbers4(g.number), integers[g.integer], o, d, tMin, tMax, t, part) ) return false;
    hit.t = t;
    hit.element = part;
    return true;
}

bool coneIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    real t;
    int part;
    return coneFirstHit(readNumbers4(g.number), integers[g.integer], o, d, tMin, tMax, t, part);
}

bool coneCollectCrossings(GeometryRecord g, rvec3 o, rvec3 d, real tMin)
{
    rvec4 cone = readNumbers4(g.number);
    real shift = coneShift(cone.z, o, d);
    AxialInterval inside;
    // An open cone has no interior
    if ( integers[g.integer] != CONE_CLOSED || !coneInterval(cone, o + shift * d, d, inside) ||
         inside.start == inside.end ) return false;
    real start = shift + inside.start;
    real end = shift + inside.end;
    if ( start >= tMin ) addCrossing(start, inside.startPart, true);
    if ( end >= tMin ) addCrossing(end, inside.endPart, false);
    return start < tMin && end >= tMin;
}

int coneClassify(GeometryRecord g, rvec3 p)
{
    rvec4 cone = readNumbers4(g.number);
    if ( integers[g.integer] != CONE_CLOSED ) return CLASSIFY_OUTSIDE;
    return classifySign(max(length(p.xy) - (cone.x + cone.y * p.z), max(-p.z, p.z - cone.z)));
}

void coneSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    // `Cone` gives no tangent nor texture coordinates: they stay as they are
    detail.normal = coneNormal(readNumbers4(g.number), hit.element, o + hit.t * d);
}

#endif
