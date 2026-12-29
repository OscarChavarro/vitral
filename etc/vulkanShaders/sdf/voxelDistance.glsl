#ifndef VOXEL_DISTANCE_GLSL
#define VOXEL_DISTANCE_GLSL

#include "geometry/geometryTables.glsl"

// `VoxelDistanceField`: distances sampled at the centers of the voxels, with a
// layer of empty samples around them, and interpolated in each cell by its
// trilinear function ([FRIS2000], section 3.3).
// integers: samples in x, y and z; number of cells with surface, and the first
//     sample of each one, i + x (j + y k)
// numbers: distance between samples in x, y and z; Lipschitz constant of the
//     field, or 0 when no voxel is filled; the samples, by x, y and z

const int VOXEL_DISTANCE_SAMPLES = 4;
const int VOXEL_DISTANCE_CELLS = 4;

struct VoxelCell {
    ivec3 index;
    rvec3 fraction;
    real outside; // Distance from the point to the samples
};

VoxelCell locateVoxelCell(GeometryRecord g, rvec3 p)
{
    ivec3 size = ivec3(integers[g.integer], integers[g.integer + 1], integers[g.integer + 2]);
    rvec3 spacing = readNumbers3(g.number);
    // The center of the first voxel is the sample 1
    rvec3 position = (p + real(1.0)) / spacing + real(0.5);
    rvec3 inside = clamp(position, rvec3(0), rvec3(size - 1));
    VoxelCell cell;
    cell.index = min(ivec3(inside), size - 2);
    cell.fraction = inside - rvec3(cell.index);
    cell.outside = length((position - inside) * spacing);
    return cell;
}

real voxelSample(GeometryRecord g, ivec3 i)
{
    return numbers[g.number + VOXEL_DISTANCE_SAMPLES +
        i.x + integers[g.integer] * (i.y + integers[g.integer + 1] * i.z)];
}

// The gradient of the trilinear function, and its value in w
rvec4 evaluateVoxelCell(GeometryRecord g, VoxelCell cell)
{
    rvec3 spacing = readNumbers3(g.number);
    rvec4 result = rvec4(0);
    for ( int corner = 0; corner < 8; corner++ ) {
        ivec3 next = ivec3(corner & 1, (corner >> 1) & 1, corner >> 2);
        rvec3 side = rvec3(next);
        rvec3 weight = side * cell.fraction + (real(1.0) - side) * (real(1.0) - cell.fraction);
        rvec3 slope = (real(2.0) * side - real(1.0)) / spacing;
        result += voxelSample(g, cell.index + next) *
            rvec4(slope * weight.yzx * weight.zxy, weight.x * weight.y * weight.z);
    }
    return result;
}

// `VoxelDistanceField::normalAt` ([HANS2022], section 3.2, see `voxelCells.glsl`):
// the mean of the unit gradients of the eight nearest cells, each one at p
rvec3 voxelNormal(GeometryRecord g, rvec3 p)
{
    ivec3 last = ivec3(integers[g.integer], integers[g.integer + 1], integers[g.integer + 2]) - 2;
    rvec3 position = (p + real(1.0)) / readNumbers3(g.number) + real(0.5);
    rvec3 first = floor(position - real(0.5));
    rvec3 fraction = position - real(0.5) - first;
    rvec3 sum = rvec3(0);
    for ( int corner = 0; corner < 8; corner++ ) {
        ivec3 next = ivec3(corner & 1, (corner >> 1) & 1, corner >> 2);
        rvec3 weight = mix(real(1.0) - fraction, fraction, equal(next, ivec3(1)));
        VoxelCell cell;
        cell.index = clamp(ivec3(first) + next, ivec3(0), last);
        cell.fraction = position - rvec3(cell.index);
        rvec3 gradient = evaluateVoxelCell(g, cell).xyz;
        real size = length(gradient);
        if ( size > real(0) ) sum += (weight.x * weight.y * weight.z / size) * gradient;
    }
    return sum;
}

real voxelDistanceSignedDistance(GeometryRecord g, rvec3 p)
{
    real steepest = numbers[g.number + 3];
    if ( steepest == real(0) ) return REAL_MAX;
    VoxelCell cell = locateVoxelCell(g, p);
    real distance = evaluateVoxelCell(g, cell).w / steepest;
    return cell.outside > real(0) ? length(rvec2(distance, cell.outside)) : distance;
}

int voxelDistanceNearestElement(GeometryRecord g, rvec3 p)
{
    return 0;
}

// The texture coordinates and the tangent are those of the face of a voxel
// with the nearest direction, as `VoxelVolume::doSignedDistanceInformation`
void voxelDistanceSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    rvec3 p = o + hit.t * d;
    rvec3 gradient = voxelNormal(g, p);
    real size = length(gradient);
    rvec3 n = size > real(0) ? gradient / size : -d;
    rvec3 a = abs(n);
    int axis = a.y > a.x ? 1 : 0;
    if ( a.z > a[axis] ) axis = 2;
    int uAxis = (axis + 1) % 3;
    int vAxis = (axis + 2) % 3;
    rvec3 tangent = rvec3(0);
    tangent[uAxis] = real(1.0);
    detail.normal = n;
    detail.tangent = normalize(tangent - dot(n, tangent) * n);
    detail.u = real(0.5) * (p[uAxis] + real(1.0));
    detail.v = real(0.5) * (p[vAxis] + real(1.0));
}

#endif
