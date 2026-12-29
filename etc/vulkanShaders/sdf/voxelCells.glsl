#ifndef VOXEL_CELLS_GLSL
#define VOXEL_CELLS_GLSL

#include "sdf/voxelDistance.glsl"

// [HANS2022] Hansson Soderlund, Herman, Evans, Alex and Akenine-Moller, Tomas.
//     "Ray Tracing of Signed Distance Function Grids", Journal of Computer
//     Graphics Techniques 11(3), 2022.
//     PDF: doc/references/[HANS2022]_*.pdf
//
// The first change of side of a ray in a volume of voxels, solved in its cells:
// `VoxelCellSurface` and `VoxelDistanceField::firstCrossing`, which explain the
// departures from the paper.
//
// The stages compiled with HARDWARE_RAYS find the cells with the ray tracing
// hardware (the sparse voxel set of section 4.1.1, over the boxes of
// `VulkanVoxelAccelerationStructure`). The other ones walk along the grid and
// jump the empty cells with the distance.

const int VOXEL_MAXIMUM_REFINEMENTS = 50;

// A ray in units of samples
struct VoxelRay {
    rvec3 o;
    rvec3 d;
};

VoxelRay toVoxelRay(GeometryRecord g, rvec3 o, rvec3 d)
{
    rvec3 spacing = readNumbers3(g.number);
    return VoxelRay((o + real(1.0)) / spacing + real(0.5), d / spacing);
}

real voxelCubic(rvec4 c, real t)
{
    return ((c.w * t + c.z) * t + c.y) * t + c.x;
}

// `VoxelCellSurface::refine`
real refineVoxelCrossing(rvec4 c, real start, real end)
{
    real first = voxelCubic(c, start);
    real last = voxelCubic(c, end);
    real precision_ = real(4.5) * REAL_EPSILON * end;
    real t = start + (end - start) * first / (first - last);
    for ( int i = 0; i < VOXEL_MAXIMUM_REFINEMENTS && end - start > precision_; i++ ) {
        real value = voxelCubic(c, t);
        if ( value < real(0) ) end = t;
        else start = t;
        real slope = (real(3.0) * c.w * t + real(2.0) * c.z) * t + c.y;
        real next = slope < real(0) ? t - value / slope : real(0.5) * (start + end);
        if ( !(next > start && next < end) ) {
            if ( abs(next - t) <= precision_ ) break;
            next = real(0.5) * (start + end);
        }
        real change = abs(next - t);
        t = next;
        if ( change <= precision_ ) break;
    }
    return t;
}

// `VoxelCellSurface::firstCrossing`, with the constants of equation 3
real voxelCellCrossing(real k[8], rvec3 o, rvec3 d, real size, bool startsInside)
{
    real m0 = o.x * o.y;
    real m1 = d.x * d.y;
    real m2 = o.x * d.y + o.y * d.x;
    real m3 = k[5] * o.z - k[1];
    real m4 = k[6] * o.z - k[2];
    real m5 = k[7] * o.z - k[3];
    rvec4 c = (startsInside ? real(1.0) : real(-1.0)) * rvec4(
        k[4] * o.z - k[0] + o.x * m3 + o.y * m4 + m0 * m5,
        d.x * m3 + d.y * m4 + m2 * m5 + d.z * (k[4] + k[5] * o.x + k[6] * o.y + k[7] * m0),
        m1 * m5 + d.z * (k[5] * d.x + k[6] * d.y + k[7] * m2),
        k[7] * m1 * d.z);
    // The crossing was lost between two cells
    if ( c.x < real(0) ) return real(0);

    rvec3 ends = rvec3(size);
    real discriminant = c.z * c.z - real(3.0) * c.w * c.y;
    if ( discriminant > real(0) ) {
        real q = -(c.z + (c.z < real(0) ? real(-1.0) : real(1.0)) * sqrt(discriminant));
        real a = c.w != real(0) ? q / (real(3.0) * c.w) : size;
        real b = q != real(0) ? c.y / q : size;
        ends.x = min(a, b);
        ends.y = max(a, b);
    }
    real start = real(0);
    for ( int i = 0; i < 3; i++ ) {
        if ( !(ends[i] > start) ) continue;
        real end = min(ends[i], size);
        if ( voxelCubic(c, end) < real(0) ) return refineVoxelCrossing(c, start, end);
        start = end;
    }
    return REAL_MAX;
}

// The constants of a cell, and if it has corners inside (x) and outside (y)
bvec2 readVoxelCell(GeometryRecord g, ivec3 cell, out real k[8])
{
    real s[8];
    bvec2 sides = bvec2(false);
    for ( int i = 0; i < 8; i++ ) {
        s[i] = voxelSample(g, cell + ivec3(i & 1, (i >> 1) & 1, i >> 2));
        if ( s[i] < real(0) ) sides.x = true;
        else sides.y = true;
    }
    real a = s[5] - s[4];
    k[0] = s[0];
    k[1] = s[1] - s[0];
    k[2] = s[2] - s[0];
    k[3] = s[3] - s[2] - k[1];
    k[4] = k[0] - s[4];
    k[5] = k[1] - a;
    k[6] = k[2] - (s[6] - s[4]);
    k[7] = k[3] - (s[7] - s[6] - a);
    return sides;
}

#ifdef HARDWARE_RAYS

layout(set = 0, binding = 11) uniform accelerationStructureEXT voxelStructure;

const float VOXEL_RAY_FAR = 3.4028235e38;

// The rounding of the interval of the hardware, away from the one of the ray
float voxelRayDistance(real t, real way)
{
    return float(min(max(t + way * real(2.4e-7) * t, real(0)), real(VOXEL_RAY_FAR)));
}

// The ray of the hardware is the one of the world, in single precision: it only
// proposes cells, which are solved in the precision of the shader. The instances
// of the bodies share 8 masks, and the ones of other bodies are passed over.
real voxelCrossing(int body, GeometryRecord g, rvec3 o, rvec3 d, VoxelRay ray, real speed, real near, real far,
    bool inside, int maximumCells)
{
    if ( numbers[g.number + 3] == real(0) || !(far > near) ) return REAL_MAX;
    real best = REAL_MAX;
    rayQueryEXT query;
    rayQueryInitializeEXT(query, voxelStructure, gl_RayFlagsNoneEXT, 1u << (body & 7), vec3(o),
        voxelRayDistance(near, real(-1.0)), vec3(d), voxelRayDistance(far, real(1.0)));
    while ( rayQueryProceedEXT(query) ) {
        if ( rayQueryGetIntersectionInstanceCustomIndexEXT(query, false) != body ) continue;
        int index = integers[g.integer + VOXEL_DISTANCE_CELLS +
            rayQueryGetIntersectionPrimitiveIndexEXT(query, false)];
        ivec2 size = ivec2(integers[g.integer], integers[g.integer + 1]);
        ivec3 cell = ivec3(index % size.x, (index / size.x) % size.y, index / (size.x * size.y));
        real enter = near;
        real leave = min(far, best);
        for ( int axis = 0; axis < 3; axis++ ) {
            if ( ray.d[axis] == real(0) ) {
                if ( ray.o[axis] < real(cell[axis]) || ray.o[axis] > real(cell[axis] + 1) ) leave = -REAL_MAX;
                continue;
            }
            real a = (real(cell[axis]) - ray.o[axis]) / ray.d[axis];
            real b = (real(cell[axis] + 1) - ray.o[axis]) / ray.d[axis];
            enter = max(enter, min(a, b));
            leave = min(leave, max(a, b));
        }
        if ( !(enter <= leave) ) continue;
        real k[8];
        readVoxelCell(g, cell, k);
        real crossing = voxelCellCrossing(k, ray.o + enter * ray.d - rvec3(cell), ray.d, leave - enter, inside);
        if ( crossing == REAL_MAX || !(enter + crossing < best) ) continue;
        best = enter + crossing;
        rayQueryGenerateIntersectionEXT(query, min(voxelRayDistance(best, real(1.0)),
            voxelRayDistance(far, real(1.0))));
    }
    return best;
}

#else

real voxelCrossing(int body, GeometryRecord g, rvec3 o, rvec3 d, VoxelRay ray, real speed, real near, real far,
    bool inside, int maximumCells)
{
    real steepest = numbers[g.number + 3];
    if ( steepest == real(0) ) return REAL_MAX;
    ivec3 lastCell = ivec3(integers[g.integer], integers[g.integer + 1], integers[g.integer + 2]) - 2;
    real t = near;
    // Outside of the samples there is no surface, and their functions have no meaning
    for ( int axis = 0; axis < 3; axis++ ) {
        if ( ray.d[axis] == real(0) ) {
            if ( ray.o[axis] < real(0) || ray.o[axis] > real(lastCell[axis] + 1) ) return REAL_MAX;
            continue;
        }
        real a = -ray.o[axis] / ray.d[axis];
        real b = (real(lastCell[axis] + 1) - ray.o[axis]) / ray.d[axis];
        t = max(t, min(a, b));
        far = min(far, max(a, b));
    }
    bool jumped = true;
    ivec3 cell = ivec3(0);
    for ( int i = 0; i < maximumCells && t < far; i++ ) {
        if ( jumped ) cell = clamp(ivec3(floor(ray.o + t * ray.d)), ivec3(0), lastCell);
        int axis = 0;
        real exit = REAL_MAX;
        for ( int j = 0; j < 3; j++ ) {
            real next = ray.d[j] == real(0) ? REAL_MAX :
                (real(cell[j] + (ray.d[j] > real(0) ? 1 : 0)) - ray.o[j]) / ray.d[j];
            if ( next < exit ) {
                exit = next;
                axis = j;
            }
        }
        exit = max(exit, t);
        real k[8];
        bvec2 sides = readVoxelCell(g, cell, k);
        rvec3 p = ray.o + t * ray.d - rvec3(cell);
        jumped = false;
        if ( all(sides) || sides.x != inside ) {
            real crossing = voxelCellCrossing(k, p, ray.d, min(exit, far) - t, inside);
            if ( crossing < REAL_MAX ) return t + crossing;
        }
        else {
            real xy = p.x * p.y;
            real value = k[0] + k[1] * p.x + k[2] * p.y + k[3] * xy -
                p.z * (k[4] + k[5] * p.x + k[6] * p.y + k[7] * xy);
            real jump = t + abs(value) / (steepest * speed);
            if ( jump > exit ) {
                jumped = true;
                t = jump;
            }
        }
        if ( !jumped ) {
            t = exit;
            cell[axis] += ray.d[axis] > real(0) ? 1 : -1;
            if ( cell[axis] < 0 || cell[axis] > lastCell[axis] ) return REAL_MAX;
        }
    }
    return REAL_MAX;
}

#endif

#endif
