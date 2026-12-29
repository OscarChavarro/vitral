#ifndef CSG_REGIONS_GLSL
#define CSG_REGIONS_GLSL

#include "geometry/body.glsl"

// Simpler expressions of a constructive solid in the cells of a grid:
// `CsgRegionGrid`, which the processor builds.
//
// [BARB2025] Barbier, Wilhem, Sanchez, Mathieu, Paris, Axel, Michel, Elie,
//     Lambert, Thibaud, Boubekeur, Tamy, Paulin, Mathias and Thonat, Theo.
//     "Lipschitz Pruning: Hierarchical Simplification of Primitive-Based SDFs",
//     Computer Graphics Forum 44(2), Eurographics 2025, 2025.
//     PDF: doc/references/[BARB2025]_*.pdf
//
// Regions, from integers[csg + CSG_REGIONS]:
//   number of cells in x, y and z, place of their numbers, place of the codes,
//   1 if the distance is convex, then a value for each cell: the place of its
//   code, from that of the codes, or -1 - i for the constant i
// A code is its size and its operators and leaves. The first one is the complete
// expression.
// Numbers: minimum corner of the grid, side of a cell, radius of the ball of a
//   cell, then the constants

const int CSG_REGIONS = 5;
const int REGION_NUMBERS = 3;
const int REGION_CODES = 4;
const int REGION_CONVEX = 5;
const int REGION_CELLS = 6;
const int REGION_CELL_SIZE = 3;
const int REGION_CELL_RADIUS = 4;
const int REGION_CONSTANTS = 5;

// Half of `CELL_MARGIN` of the CPU: a ray goes beyond a cell by this part of its
// radius, and is still in the ball where the expression of the cell is valid
const real REGION_BEYOND = real(5.0e-4);
const real REGION_ROUNDINGS = real(4.0);

struct RegionCell {
    bool isFar;    // There is only a constant
    real constant;
    int code;      // Place in integers[]
    int codeSize;
    real limit;    // Of the advance of a ray
};

ivec3 regionSize(int regions)
{
    return ivec3(integers[regions], integers[regions + 1], integers[regions + 2]);
}

// How far a ray outside the box of the grid is from it, or REAL_MAX
real advanceToRegions(rvec3 low, rvec3 high, rvec3 o, rvec3 d, real t)
{
    rvec3 inverse = inverseDirection(d);
    rvec3 a = (low - o) * inverse;
    rvec3 b = (high - o) * inverse;
    rvec3 near = min(a, b);
    rvec3 far = max(a, b);
    real enter = max(t, max(near.x, max(near.y, near.z)));
    return enter <= min(far.x, min(far.y, far.z)) ? enter - t : REAL_MAX;
}

// What a constructive solid is around the point o + t d of a ray in its
// coordinates. The limit, up to `rest`, is only for `advances`.
RegionCell findRegion(int regions, rvec3 o, rvec3 d, real t, bool advances, real rest)
{
    int place = integers[regions + REGION_NUMBERS];
    int codes = integers[regions + REGION_CODES];
    rvec3 low = readNumbers3(place);
    real size = numbers[place + REGION_CELL_SIZE];
    real radius = numbers[place + REGION_CELL_RADIUS];
    ivec3 count = regionSize(regions);
    rvec3 p = o + t * d;
    rvec3 position = (p - low) / size;
    bool isInside = all(greaterThanEqual(position, rvec3(0))) && all(lessThan(position, rvec3(count)));

    RegionCell cell;
    cell.isFar = false;
    cell.constant = real(0);
    cell.limit = rest;
    int content = 0;
    // In single precision, the least that a ray advances
    real beyond = advances ? max(REGION_BEYOND * radius / length(d), REGION_ROUNDINGS * REAL_EPSILON * t) : real(0);
    if ( !isInside ) {
        // The solid is in the box
        rvec3 high = low + size * rvec3(count);
        real distance = length(max(max(low - p, p - high), rvec3(0)));
        cell.isFar = advances || (integers[regions + REGION_CONVEX] == 0 && distance > radius);
        cell.constant = advances ? real(1.0) : distance;
        if ( advances ) cell.limit = min(rest, advanceToRegions(low, high, o, d, t) + beyond);
    }
    else {
        ivec3 index = ivec3(position);
        content = integers[regions + REGION_CELLS + index.x + count.x * (index.y + count.y * index.z)];
        if ( advances ) {
            rvec3 side = low + size * (rvec3(index) + rvec3(greaterThan(d, rvec3(0))));
            rvec3 exits = (side - o) * inverseDirection(d) - t;
            // A coordinate that does not change has no exit
            exits = mix(exits, rvec3(REAL_MAX), equal(d, rvec3(0)));
            cell.limit = min(rest, max(real(0), min(exits.x, min(exits.y, exits.z))) + beyond);
        }
        if ( content < 0 ) {
            cell.isFar = true;
            cell.constant = numbers[place + REGION_CONSTANTS - 1 - content];
        }
    }
    cell.code = codes + max(content, 0) + 1;
    cell.codeSize = cell.isFar ? 0 : integers[cell.code - 1];
    return cell;
}

#endif
