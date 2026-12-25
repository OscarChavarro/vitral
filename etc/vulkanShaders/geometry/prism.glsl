#ifndef PRISM_GLSL
#define PRISM_GLSL

#include "geometry/geometryTables.glsl"

// `Prism`: a simple polygon on z = 0, counterclockwise, swept along +Z.
// numbers: height, minimum x, y and maximum x, y of the polygon, then x, y of
//     each vertex
// integers: number of vertices
// element: PRISM_BOTTOM, PRISM_TOP or PRISM_FIRST_WALL plus the edge, which
//     goes from the vertex of its number to the next one

const int PRISM_BOTTOM = 0;
const int PRISM_TOP = 1;
const int PRISM_FIRST_WALL = 2;
const int PRISM_VERTICES = 5;

rvec2 prismVertex(int n, int i)
{
    return rvec2(numbers[n + PRISM_VERTICES + 2 * i], numbers[n + PRISM_VERTICES + 1 + 2 * i]);
}

// Whether a point is inside the polygon, 0 when it is on its boundary
int prismClassifyBase(GeometryRecord g, rvec2 p)
{
    int count = integers[g.integer];
    bool inside = false;
    rvec2 a = prismVertex(g.number, count - 1) - p;
    for ( int i = 0; i < count; i++ ) {
        rvec2 b = prismVertex(g.number, i) - p;
        real side = a.x * b.y - a.y * b.x;
        if ( side == real(0) && a.x * b.x <= real(0) && a.y * b.y <= real(0) ) return 0;
        // The edge crosses the half line towards +X
        if ( (a.y > real(0)) != (b.y > real(0)) && (side > real(0)) == (b.y > a.y) ) inside = !inside;
        a = b;
    }
    return inside ? 1 : -1;
}

struct PrismLine {
    rvec2 p; // The line p + t d, seen on z = 0
    rvec2 d;
    real size; // d . d, or 0 when the line is parallel to the walls
    real start; // Its part between the planes of the caps
    real end;
    int startCap;
    int endCap;
};

// Moves the origin to the point of the line that is nearest to the middle of
// the prism; returns false when the line misses its box
bool prismLine(GeometryRecord g, rvec3 o, rvec3 d, out PrismLine line, out real shift)
{
    real height = numbers[g.number];
    rvec2 minimum = rvec2(numbers[g.number + 1], numbers[g.number + 2]);
    rvec2 maximum = rvec2(numbers[g.number + 3], numbers[g.number + 4]);
    rvec2 middle = real(0.5) * (minimum + maximum);
    shift = dot(rvec3(middle, real(0.5) * height) - o, d);
    rvec3 p = o + shift * d;
    line.p = p.xy;
    line.d = d.xy;
    line.size = dot(d.xy, d.xy);
    line.start = -REAL_MAX;
    line.end = REAL_MAX;
    line.startCap = PRISM_BOTTOM;
    line.endCap = PRISM_TOP;
    if ( d.z == real(0) ) {
        if ( p.z <= real(0) || p.z >= height ) return false;
    }
    else {
        real bottom = -p.z / d.z;
        real top = (height - p.z) / d.z;
        bool upwards = d.z > real(0);
        line.start = upwards ? bottom : top;
        line.end = upwards ? top : bottom;
        line.startCap = upwards ? PRISM_BOTTOM : PRISM_TOP;
        line.endCap = upwards ? PRISM_TOP : PRISM_BOTTOM;
    }
    if ( line.size < REAL_EPSILON * REAL_EPSILON ) {
        line.size = real(0);
        return prismClassifyBase(g, line.p) > 0;
    }
    rvec2 reach = real(0.5) * (maximum - minimum) + abs(middle) * (real(8.0) * REAL_EPSILON);
    rvec2 q = line.p - middle;
    return abs(q.x * d.y - q.y * d.x) <=
        (abs(d.x) * reach.y + abs(d.y) * reach.x) * (real(1.0) + real(8.0) * REAL_EPSILON);
}

// First crossing of the polygon after the parameter `after` (REAL_MAX without
// it), and whether the line is inside the polygon just after `after`: the
// parity of the crossings until there.
// A vertex on the line counts as displaced to its positive side, so their
// number is always even, and a line through a vertex crosses its two edges at
// the same place: that is no boundary, and is skipped.
bool prismNextWall(GeometryRecord g, PrismLine line, real after, out real next, out int wall)
{
    int count = integers[g.integer];
    next = REAL_MAX;
    wall = 0;
    if ( line.size == real(0) ) return true;
    // As many turns as pairs of crossings, and one more
    for ( int turn = 0; turn <= count / 2; turn++ ) {
        bool inside = false;
        bool isPaired = false;
        next = REAL_MAX;
        rvec2 a = prismVertex(g.number, count - 1) - line.p;
        real sideA = line.d.x * a.y - line.d.y * a.x;
        for ( int i = 0; i < count; i++ ) {
            rvec2 b = prismVertex(g.number, i) - line.p;
            real sideB = line.d.x * b.y - line.d.y * b.x;
            if ( (sideA < real(0)) != (sideB < real(0)) ) {
                // Always between the vertices, also for an edge almost
                // parallel to the line
                real t = dot(mix(a, b, sideA / (sideA - sideB)), line.d) / line.size;
                if ( t <= after ) inside = !inside;
                else if ( t < next ) {
                    next = t;
                    wall = PRISM_FIRST_WALL + (i == 0 ? count : i) - 1;
                    isPaired = false;
                }
                else if ( t == next ) isPaired = !isPaired;
            }
            a = b;
            sideA = sideB;
        }
        if ( !isPaired || next == REAL_MAX ) return inside;
        after = next;
    }
    return false;
}

bool prismIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    PrismLine line;
    real shift;
    if ( !prismLine(g, o, d, line, shift) || shift + line.end <= tMin || shift + line.start >= tMax ) return false;
    real next;
    int wall;
    bool startsBefore = shift + line.start <= tMin;
    real after = startsBefore ? tMin - shift : line.start;
    bool inside = prismNextWall(g, line, after, next, wall);
    real t = next;
    int element = wall;
    if ( inside && !startsBefore ) {
        t = line.start;
        element = line.startCap;
    }
    else if ( next >= line.end ) {
        if ( !inside ) return false;
        t = line.end;
        element = line.endCap;
    }
    t += shift;
    if ( !(t > tMin && t < tMax) ) return false;
    hit.t = t;
    hit.element = element;
    return true;
}

bool prismIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    GeometryHit hit;
    return prismIntersectClosest(g, o, d, tMin, tMax, hit);
}

bool prismCollectCrossings(GeometryRecord g, rvec3 o, rvec3 d, real tMin)
{
    PrismLine line;
    real shift;
    if ( !prismLine(g, o, d, line, shift) || shift + line.end < tMin ) return false;
    real next;
    int wall;
    bool startsBefore = shift + line.start < tMin;
    bool inside = prismNextWall(g, line, startsBefore ? tMin - shift : line.start, next, wall);
    bool startsInside = inside && startsBefore;
    if ( inside && !startsBefore ) addCrossing(shift + line.start, line.startCap, true);
    while ( next < line.end && !crossingOverflow ) {
        inside = !inside;
        addCrossing(shift + next, wall, inside);
        prismNextWall(g, line, next, next, wall);
    }
    if ( inside ) addCrossing(shift + line.end, line.endCap, false);
    return startsInside;
}

int prismClassify(GeometryRecord g, rvec3 p)
{
    real height = numbers[g.number];
    if ( p.z < real(0) || p.z > height ) return CLASSIFY_OUTSIDE;
    int side = prismClassifyBase(g, p.xy);
    if ( side < 0 ) return CLASSIFY_OUTSIDE;
    return side == 0 || p.z == real(0) || p.z == height ? CLASSIFY_BOUNDARY : CLASSIFY_INSIDE;
}

void prismSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    rvec3 p = o + hit.t * d;
    if ( hit.element < PRISM_FIRST_WALL ) {
        rvec2 minimum = rvec2(numbers[g.number + 1], numbers[g.number + 2]);
        rvec2 maximum = rvec2(numbers[g.number + 3], numbers[g.number + 4]);
        rvec2 uv = (p.xy - minimum) / (maximum - minimum);
        detail.normal = rvec3(0, 0, hit.element == PRISM_TOP ? 1 : -1);
        detail.tangent = rvec3(1, 0, 0);
        detail.u = uv.x;
        detail.v = uv.y;
        return;
    }
    int count = integers[g.integer];
    int edge = hit.element - PRISM_FIRST_WALL;
    rvec2 a = prismVertex(g.number, edge);
    rvec2 e = prismVertex(g.number, edge + 1 == count ? 0 : edge + 1) - a;
    real size = length(e);
    detail.normal = rvec3(e.y / size, -e.x / size, 0);
    detail.tangent = rvec3(e / size, 0);
    detail.u = (real(edge) + dot(p.xy - a, e) / (size * size)) / real(count);
    detail.v = p.z / numbers[g.number];
}

#endif
