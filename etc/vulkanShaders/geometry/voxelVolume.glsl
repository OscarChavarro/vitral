#ifndef VOXEL_VOLUME_GLSL
#define VOXEL_VOLUME_GLSL

#include "geometry/geometryTables.glsl"

// `VoxelVolume`: the cubes of the filled voxels of the cube from -1 to 1. A
// hit is the face through which the ray enters a filled voxel from one that
// is not, or from outside; the faces through which it leaves do not count.
// integers: voxels in x, y and z; greatest level n; for each level from 0 to
//     n the place of its words and its number of blocks in x and in y; the
//     words, two for each block
// element: twice the axis of the face, plus 1 if its normal is positive
//
// A cell of level k has 4^k voxels per side. A block is 4 x 4 x 4 cells: a
// bit for each one that has some filled voxel, by x, y and z. The ray crosses
// an empty cell of any level in one step, and goes down into the other ones.

bool hasFilledVoxels(GeometryRecord g, int level, ivec3 voxel)
{
    ivec3 cell = voxel >> (2 * level);
    ivec3 block = cell >> 2;
    ivec3 inBlock = cell & 3;
    int place = g.integer + 4 + 3 * level;
    int word = g.integer + integers[place] +
        2 * ((block.z * integers[place + 2] + block.y) * integers[place + 1] + block.x) + (inBlock.z >> 1);
    int bit = inBlock.x + 4 * inBlock.y + 16 * (inBlock.z & 1);
    return ((integers[word] >> bit) & 1) != 0;
}

bool voxelVolumeIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    // In voxels; the distances stay the ones of the ray
    ivec3 size = ivec3(integers[g.integer], integers[g.integer + 1], integers[g.integer + 2]);
    rvec3 scale = real(0.5) * rvec3(size);
    rvec3 slope = d * scale;
    real entry = -REAL_MAX;
    real exit = REAL_MAX;
    int axis = 0;
    for ( int i = 0; i < 3; i++ ) {
        if ( slope[i] == real(0) ) {
            if ( abs(o[i]) > real(1.0) ) return false;
            continue;
        }
        real a = (real(-1.0) - o[i]) / d[i];
        real b = (real(1.0) - o[i]) / d[i];
        if ( min(a, b) > entry ) {
            entry = min(a, b);
            axis = i;
        }
        exit = min(exit, max(a, b));
    }
    real origin = max(entry, tMin);
    if ( exit < origin || origin >= tMax ) return false;
    rvec3 q = (o + origin * d + real(1.0)) * scale;
    real last = min(exit, tMax) - origin;
    ivec3 voxel = clamp(ivec3(floor(q)), ivec3(0), size - 1);
    int topLevel = integers[g.integer + 3];
    int level = topLevel;
    real r = real(0);
    // A ray that starts in a filled voxel has to leave it first
    bool isFilled = !(entry > tMin) && hasFilledVoxels(g, 0, voxel);

    while ( true ) {
        if ( hasFilledVoxels(g, level, voxel) ) {
            if ( level > 0 ) {
                level--;
                continue;
            }
            if ( !isFilled ) {
                real t = r + origin;
                if ( !(t > tMin && t < tMax) ) return false;
                hit.t = t;
                hit.element = 2 * axis + (d[axis] < real(0) ? 1 : 0);
                return true;
            }
        }
        else isFilled = false;

        ivec3 low = (voxel >> (2 * level)) << (2 * level);
        ivec3 high = min(low + (1 << (2 * level)), size);
        real end = REAL_MAX;
        for ( int i = 0; i < 3; i++ ) {
            if ( slope[i] == real(0) ) continue;
            real toPlane = ((slope[i] > real(0) ? high[i] : low[i]) - q[i]) / slope[i];
            if ( toPlane < end ) {
                end = toPlane;
                axis = i;
            }
        }
        r = max(r, end);
        if ( r > last ) return false;
        // In the other axes the voxel only advances
        ivec3 reached = ivec3(floor(q + r * slope));
        for ( int i = 0; i < 3; i++ ) {
            reached[i] = slope[i] >= real(0) ? max(reached[i], voxel[i]) : min(reached[i], voxel[i]);
        }
        voxel = clamp(reached, low, high - 1);
        voxel[axis] = slope[axis] > real(0) ? high[axis] : low[axis] - 1;
        if ( voxel[axis] < 0 || voxel[axis] >= size[axis] ) return false;
        level = min(level + 1, topLevel);
    }
    return false;
}

bool voxelVolumeIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    GeometryHit hit;
    return voxelVolumeIntersectClosest(g, o, d, tMin, tMax, hit);
}

void voxelVolumeSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    rvec3 p = o + hit.t * d;
    int axis = hit.element >> 1;
    int uAxis = (axis + 1) % 3;
    int vAxis = (axis + 2) % 3;
    detail.normal = rvec3(0);
    detail.normal[axis] = (hit.element & 1) != 0 ? real(1.0) : real(-1.0);
    detail.tangent = rvec3(0);
    detail.tangent[uAxis] = real(1.0);
    detail.u = real(0.5) * (p[uAxis] + real(1.0));
    detail.v = real(0.5) * (p[vAxis] + real(1.0));
}

#endif
