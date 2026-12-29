#ifndef HEIGHT_FIELD_GLSL
#define HEIGHT_FIELD_GLSL

#include "geometry/box.glsl"
#include "geometry/geometryTables.glsl"

// `HeightFieldSolid`: the part of a box below a surface of heights h(x, z),
// given at the integer points of a grid, with two triangles per cell that
// meet at its diagonal from (x + 1, z) to (x, z + 1).
// numbers: minimum and maximum corners of the box (6), as `Box`; the heights,
//     by rows of x; the smallest and greatest height of each node (2); the
//     greatest slope of the triangles
// integers: cells in x, cells in z, greatest level n; for each level from 1
//     to n the place of its nodes in numbers[] and its number of nodes in x;
//     the place of the greatest slope
// element: a face of the box, as `Box`, or HEIGHT_FIELD_SURFACE + twice the
//     cell (x + z cells in x) + 0 for the triangle of (x, z), 1 for the other
//
// A node of level k has 2^k x 2^k cells. The ray walks the nodes from one to
// the next and goes down only into the ones whose heights it may cross, as
// the maximum mipmaps of [TEVS2008], with the minimum too, because it can
// also travel below the surface. It needs no stack.
//
// [TEVS2008] Tevs, Art. Ihrke, Ivo. Seidel, Hans-Peter. "Maximum Mipmaps for
//     Fast, Accurate, and Scalable Dynamic Height Field Rendering",
//     Proceedings of the Symposium on Interactive 3D Graphics and Games, 2008.

const int HEIGHT_FIELD_SURFACE = 8;

real fieldHeight(GeometryRecord g, int x, int z)
{
    return numbers[g.number + 6 + z * (integers[g.integer] + 1) + x];
}

// Slopes along x and z of a triangle, and its height at its corner of right
// angle, which is (x, z) or (x + 1, z + 1)
rvec3 fieldTriangle(GeometryRecord g, ivec2 cell, bool isSecond)
{
    real y2 = fieldHeight(g, cell.x + 1, cell.y);
    real y3 = fieldHeight(g, cell.x, cell.y + 1);
    if ( isSecond ) {
        real y4 = fieldHeight(g, cell.x + 1, cell.y + 1);
        return rvec3(y4 - y3, y4 - y2, y4);
    }
    real y1 = fieldHeight(g, cell.x, cell.y);
    return rvec3(y2 - y1, y3 - y1, y1);
}

int fieldElement(GeometryRecord g, ivec2 cell, bool isSecond)
{
    return HEIGHT_FIELD_SURFACE + 2 * (cell.y * integers[g.integer] + cell.x) + (isSecond ? 1 : 0);
}

struct FieldWalk {
    bool addsCrossings; // All of them to the list, or else stop at the first
    bool isStarted;
    bool startsInside;
    bool isInside;
    real t;             // First crossing, or REAL_MAX
    int element;
};

// The ray is inside or not from t on; returns whether the walk has finished
bool setFieldState(inout FieldWalk walk, bool isInside, real t, int element)
{
    if ( walk.isStarted && walk.isInside == isInside ) return false;
    if ( !walk.isStarted ) walk.startsInside = isInside;
    bool isCrossing = walk.isStarted;
    walk.isStarted = true;
    walk.isInside = isInside;
    if ( !isCrossing ) return false;
    if ( walk.addsCrossings ) {
        addCrossing(t, element, isInside);
        return false;
    }
    walk.t = t;
    walk.element = element;
    return true;
}

FieldWalk walkHeightField(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, bool addsCrossings)
{
    FieldWalk walk;
    walk.addsCrossings = addsCrossings;
    walk.isStarted = false;
    walk.startsInside = false;
    walk.isInside = false;
    walk.t = REAL_MAX;
    walk.element = 0;
    real entry;
    real exit;
    int entryFace;
    int exitFace;
    if ( !boxClip(g, o, d, entry, exit, entryFace, exitFace) || !(exit > max(entry, tMin)) || entry >= tMax ) {
        return walk;
    }
    // Distances from the point where the ray enters the box
    real origin = max(entry, tMin);
    rvec3 q = o + origin * d;
    bool endsInside = tMax < exit; // The box, not necessarily the solid
    real size = min(exit, tMax) - origin;
    ivec2 cells = ivec2(integers[g.integer], integers[g.integer + 1]);
    int topLevel = integers[g.integer + 2];
    rvec2 planar = rvec2(q.x, q.z);
    rvec2 slope = rvec2(d.x, d.z);
    ivec2 cell = clamp(ivec2(floor(planar)), ivec2(0), cells - 1);
    int level = topLevel;
    real r = real(0);
    if ( entry > tMin ) {
        // Outside of the box before it
        walk.isStarted = true;
    }

    while ( true ) {
        ivec2 low = (cell >> level) << level;
        ivec2 high = min(low + (1 << level), cells);
        real endX = slope.x == real(0) ? REAL_MAX :
            ((slope.x > real(0) ? high.x : low.x) - planar.x) / slope.x;
        real endZ = slope.y == real(0) ? REAL_MAX :
            ((slope.y > real(0) ? high.y : low.y) - planar.y) / slope.y;
        real end = max(r, min(size, min(endX, endZ)));
        real y0 = q.y + r * d.y;
        real y1 = q.y + end * d.y;

        real lowest;
        real highest;
        if ( level > 0 ) {
            int place = g.integer + 3 + 2 * (level - 1);
            int node = g.number + integers[place] +
                2 * ((cell.y >> level) * integers[place + 1] + (cell.x >> level));
            lowest = numbers[node];
            highest = numbers[node + 1];
        }
        else {
            real h1 = fieldHeight(g, cell.x, cell.y);
            real h2 = fieldHeight(g, cell.x + 1, cell.y);
            real h3 = fieldHeight(g, cell.x, cell.y + 1);
            real h4 = fieldHeight(g, cell.x + 1, cell.y + 1);
            lowest = min(min(h1, h2), min(h3, h4));
            highest = max(max(h1, h2), max(h3, h4));
        }
        bool isAbove = min(y0, y1) > highest;
        bool isBelow = max(y0, y1) < lowest;
        // The first point of the walk may be the entry to the solid
        int element = r == real(0) ? entryFace : fieldElement(g, cell, false);
        if ( isAbove || isBelow ) {
            if ( setFieldState(walk, isBelow, r + origin, element) ) return walk;
        }
        else if ( level > 0 ) {
            level--;
            continue;
        }
        else {
            // Side of the diagonal: positive in the second triangle
            rvec2 inCell = planar - rvec2(cell);
            real side = inCell.x + inCell.y - real(1.0);
            real sideSlope = slope.x + slope.y;
            bool isSecond = side + r * sideSlope > real(0);
            bool endsSecond = side + end * sideSlope > real(0);
            real begin = r;
            for ( int piece = 0; piece < 2; piece++ ) {
                real pieceEnd = end;
                if ( isSecond != endsSecond ) pieceEnd = clamp(-side / sideSlope, begin, end);
                rvec3 triangle = fieldTriangle(g, cell, isSecond);
                rvec2 corner = isSecond ? inCell - real(1.0) : inCell;
                // Height over the plane of the triangle, linear along the ray
                real above = q.y - triangle.z - dot(corner, triangle.xy);
                real aboveSlope = d.y - dot(slope, triangle.xy);
                if ( r == real(0) && piece == 0 &&
                     setFieldState(walk, above < real(0), origin, entryFace) ) return walk;
                bool endsBelow = above + pieceEnd * aboveSlope < real(0);
                if ( walk.isInside != endsBelow ) {
                    real root = clamp(-above / aboveSlope, begin, pieceEnd);
                    if ( setFieldState(walk, endsBelow, root + origin, fieldElement(g, cell, isSecond)) ) {
                        return walk;
                    }
                }
                if ( isSecond == endsSecond ) break;
                isSecond = endsSecond;
                begin = pieceEnd;
            }
        }

        r = end;
        if ( r >= size ) break;
        // To the next node; in the other axis the cell only advances
        ivec2 reached = ivec2(floor(planar + r * slope));
        reached.x = slope.x >= real(0) ? max(reached.x, cell.x) : min(reached.x, cell.x);
        reached.y = slope.y >= real(0) ? max(reached.y, cell.y) : min(reached.y, cell.y);
        cell = clamp(reached, low, high - 1);
        if ( endX <= endZ ) cell.x = slope.x > real(0) ? high.x : low.x - 1;
        else cell.y = slope.y > real(0) ? high.y : low.y - 1;
        if ( any(lessThan(cell, ivec2(0))) || any(greaterThanEqual(cell, cells)) ) break;
        level = min(level + 1, topLevel);
    }
    if ( walk.isInside && !endsInside ) setFieldState(walk, false, exit, exitFace);
    return walk;
}

bool heightFieldIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    FieldWalk walk = walkHeightField(g, o, d, tMin, tMax, false);
    if ( !(walk.t > tMin && walk.t < tMax) ) return false;
    hit.t = walk.t;
    hit.element = walk.element;
    return true;
}

bool heightFieldIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    GeometryHit hit;
    return heightFieldIntersectClosest(g, o, d, tMin, tMax, hit);
}

bool heightFieldCollectCrossings(GeometryRecord g, rvec3 o, rvec3 d, real tMin)
{
    // From outside of the box the walk starts outside
    return walkHeightField(g, o, d, tMin, REAL_MAX, true).startsInside;
}

int heightFieldClassify(GeometryRecord g, rvec3 p)
{
    int side = boxClassify(g, p);
    if ( side == CLASSIFY_OUTSIDE ) return side;
    ivec2 cell = clamp(ivec2(floor(rvec2(p.x, p.z))), ivec2(0),
        ivec2(integers[g.integer], integers[g.integer + 1]) - 1);
    rvec2 inCell = rvec2(p.x, p.z) - rvec2(cell);
    bool isSecond = inCell.x + inCell.y > real(1.0);
    rvec3 triangle = fieldTriangle(g, cell, isSecond);
    int surface = classifySign(p.y - triangle.z - dot(isSecond ? inCell - real(1.0) : inCell, triangle.xy));
    return surface == CLASSIFY_INSIDE ? side : surface;
}

void heightFieldSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    // The class gives neither tangent nor texture coordinates
    if ( hit.element < HEIGHT_FIELD_SURFACE ) {
        rvec3 tangent = detail.tangent;
        boxSurfaceDetail(g, o, d, hit, detail);
        detail.tangent = tangent;
        return;
    }
    int triangle = hit.element - HEIGHT_FIELD_SURFACE;
    int cell = triangle >> 1;
    int cellsX = integers[g.integer];
    rvec3 slopes = fieldTriangle(g, ivec2(cell % cellsX, cell / cellsX), (triangle & 1) != 0);
    detail.normal = normalize(rvec3(-slopes.x, real(1.0), -slopes.y));
}

#endif
