#ifndef BODY_DISTANCE_GLSL
#define BODY_DISTANCE_GLSL

#include "sdf/distanceDispatch.glsl"
#include "geometry/body.glsl"
#include "sdf/csgRegions.glsl"

// Signed distances of the bodies: `SimpleBody::signedDistance` and `CsgTree`.
//
// The scenes with distances (`VulkanPreparedScene::setSignedDistances`) have
// more numbers after the 24 of a placement:
//   the factor from local distances to bounds of the outer ones, and whether
//   the distance is convex
// and only the bodies of the scene, not the leaves of the constructive solids
//   largest coordinate of the origins of the body and of its leaves, minimum
//   and maximum corners of the box of the body (6), and whether it has a box
//   (BODY_BOX_FINITE...)

const int BODY_DISTANCE_SCALE = 24;
const int BODY_CONVEX = 25;
const int BODY_REACH = 26;
const int BODY_BOX = 27;
const int BODY_BOX_KIND = 33;
const int BODY_BOX_FINITE = 0;
const int BODY_BOX_EMPTY = 1;

// Of the difference of two distances
const real ADVANCE_ROUNDINGS = real(4.5);

// Operands that wait in the evaluation of a constructive solid:
// VulkanPreparedScene::MAXIMUM_CSG_DEPTH
const int CSG_DISTANCE_STACK_SIZE = 32;

// Which surface of a body is the nearest one
struct NearestSurface {
    int leaf; // -1 when the body is not a constructive solid
    bool reversed;
};

// [GALI2020] Galin, Eric, Guerin, Eric, Paris, Axel and Peytavie, Adrien.
//     "Segment Tracing Using Local Lipschitz Bounds", Computer Graphics Forum
//     39(2), Eurographics 2020, 2020.
//     PDF: doc/references/[GALI2020]_*.pdf
//
// `Geometry::signedAdvance` for an operand, with a ray in the coordinates of its
// parent
real leafAdvance(BodyRecord leaf, rvec3 o, rvec3 d, real t, real size)
{
    o = toLocalPoint(leaf.placement, o);
    d = toLocalDirection(leaf.placement, d);
    real value;
    real advance;
    if ( hasField(leaf.geometry) ) {
        rvec3 segment = geometrySampleSegment(leaf.geometry, o, d, t, size);
        value = segment.x;
        real towardsSurface = value > real(0) ? -segment.y : segment.z;
        advance = towardsSurface * size > abs(value) ? abs(value) / towardsSurface : size;
        return value < real(0) ? -advance : value > real(0) ? advance : real(0);
    }
    // First at the position, and then behind it, for the slope of a convex distance
    advance = real(0);
    for ( int i = 0; i < 2; i++ ) {
        rvec3 p = o + (t - advance) * d;
        real distance = geometrySignedDistance(leaf.geometry, p);
        if ( i == 0 ) {
            value = distance;
            advance = abs(value) / length(d);
            if ( value <= real(0) || numbers[leaf.placement + BODY_CONVEX] == real(0) ) break;
        }
        else {
            real decrease = distance - value +
                ADVANCE_ROUNDINGS * REAL_EPSILON * (abs(p.x) + abs(p.y) + abs(p.z) + value);
            advance = decrease * size > value * advance ? max(advance, value * advance / decrease) : size;
        }
    }
    advance = min(advance, size);
    return value < real(0) ? -advance : advance;
}

// [REIN2011], section 3.4: the point goes to the coordinates of the solid, and
// the distance is multiplied by the smallest scale. Section 3.4.3: the minimum
// of the distances for a union, the maximum for an intersection, and that with
// the opposite distance for a difference. The surface is that of the operand
// which gives the value.
//
// Departure: in the paper the tree of the scene is translated to the source of
// a shader, which is compiled for each scene. Here the shader is always the
// same, and reads the tree from the tables, as postfix code (see `body.glsl`).
//
// With `advances` the operands give in place of the distance how far the ray
// may advance from o + t d without crossing them, up to `size`: see
// `Geometry::signedAdvance` and `CsgTree::signedAdvance`. `surface` is then not
// the nearest one: that needs the distances. Only the shaders that
// have BODY_ADVANCES pay for it. It is the same function because the compilers
// expand each call.
//
// With regions (`csgRegions.glsl`) the code is that of the cell of the point. An
// advance goes from cell to cell, as in `CsgRegionGrid::signedAdvance`; the other
// queries make only one turn of the loop.
real bodyDistance(int body, rvec3 o, rvec3 d, real t, bool advances, real size, out NearestSurface surface)
{
    BodyRecord record = bodyRecords[body];
    bool isCsg = HAS_CSG_BODIES && record.csg >= 0;
    advances = BODY_ADVANCES && advances;
    // A body that is not a constructive solid is the only operand
    int firstLeaf = body;
    int code = 0;
    int codeSize = 1;
    rvec3 p = o + t * d;
    if ( isCsg ) {
        p = toLocalPoint(record.placement, p);
        if ( advances ) {
            o = toLocalPoint(record.placement, o);
            d = toLocalDirection(record.placement, d);
        }
        firstLeaf = integers[record.csg + 2];
        code = integers[record.csg + 3];
        codeSize = integers[record.csg + 4];
    }
    int regions = isCsg ? integers[record.csg + CSG_REGIONS] : -1;
    int turns = 1;
    if ( regions >= 0 ) {
        if ( advances ) {
            ivec3 count = regionSize(regions);
            turns = 2 * (count.x + count.y + count.z);
        }
        else {
            // The point in the coordinates of the solid
            o = p;
            d = rvec3(0);
            t = real(0);
        }
    }
    real distances[CSG_DISTANCE_STACK_SIZE];
    int leaves[CSG_DISTANCE_STACK_SIZE]; // 2 leaf + 1 if it is reversed
    distances[0] = real(0);
    leaves[0] = 0;
    real advanced = real(0);
    real side = real(0);
    for ( int turn = 0; turn < turns; turn++ ) {
        real position = t + advanced;
        real limit = size - advanced;
        RegionCell cell;
        cell.isFar = false;
        if ( regions >= 0 ) {
            cell = findRegion(regions, o, d, position, advances, limit);
            code = cell.code;
            codeSize = cell.codeSize;
            limit = cell.limit;
        }
        int stackSize = 0;
        for ( int i = 0; i < codeSize; i++ ) {
            int operation = isCsg ? integers[code + i] : 0;
            if ( operation >= 0 ) {
                BodyRecord leaf = bodyRecords[firstLeaf + operation];
                distances[stackSize] = advances ? leafAdvance(leaf, o, d, position, limit) :
                    numbers[leaf.placement + BODY_DISTANCE_SCALE] *
                    geometrySignedDistance(leaf.geometry, toLocalPoint(leaf.placement, p));
                leaves[stackSize++] = 2 * operation;
                continue;
            }
            if ( operation == CSG_COMPLEMENT ) {
                distances[stackSize - 1] = -distances[stackSize - 1];
                leaves[stackSize - 1] ^= 1;
                continue;
            }
            stackSize--;
            real other = operation == CSG_DIFFERENCE ? -distances[stackSize] : distances[stackSize];
            if ( operation == CSG_UNION ? other < distances[stackSize - 1] : other > distances[stackSize - 1] ) {
                distances[stackSize - 1] = other;
                leaves[stackSize - 1] = operation == CSG_DIFFERENCE ? leaves[stackSize] ^ 1 : leaves[stackSize];
            }
        }
        if ( cell.isFar ) distances[0] = !advances ? cell.constant : cell.constant < real(0) ? -limit : limit;
        if ( regions >= 0 && advances ) {
            real value = distances[0];
            if ( turn > 0 && value * side <= real(0) ) break; // The surface is between both cells
            side = value;
            advanced += abs(value);
            if ( abs(value) < limit || advanced >= size ) break;
        }
    }
    if ( regions >= 0 && advances ) distances[0] = side < real(0) ? -min(advanced, size) : min(advanced, size);
    surface.leaf = isCsg ? leaves[0] >> 1 : -1;
    surface.reversed = isCsg && (leaves[0] & 1) != 0;
    return isCsg && !advances ? numbers[record.placement + BODY_DISTANCE_SCALE] * distances[0] : distances[0];
}

// The hit of a ray at a distance where it is on a surface of a body
BodyHit bodyHitAt(int body, NearestSurface surface, rvec3 p, real t)
{
    BodyRecord record = bodyRecords[body];
    rvec3 local = toLocalPoint(record.placement, p);
    if ( surface.leaf >= 0 ) {
        record = bodyRecords[integers[record.csg + 2] + surface.leaf];
        local = toLocalPoint(record.placement, local);
    }
    BodyHit hit;
    hit.hit.t = t;
    hit.hit.u = real(0);
    hit.hit.v = real(0);
    hit.hit.element = geometryNearestElement(record.geometry, local);
    hit.body = body;
    hit.leaf = surface.leaf;
    hit.reversed = surface.reversed;
    return hit;
}

#endif
