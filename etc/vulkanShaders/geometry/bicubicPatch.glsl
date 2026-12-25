#ifndef BICUBIC_PATCH_GLSL
#define BICUBIC_PATCH_GLSL

#include "geometry/geometryTables.glsl"
#include "geometry/triangleMesh.glsl"

// `ParametricBiCubicPatch`, as `_ParametricBiCubicPatchIntersector`: a grid of
// cells of two triangles finds the hit, and a Newton iteration takes it to the
// exact surface. The silhouette is therefore the one of the grid.
// integers: cells per side n, then the cell (n i + j) of each position of the
//     leaves of the hierarchy
// numbers: 4 x 4 control points, then (n + 1) x (n + 1) points of the grid; the
//     parameter u advances with the row and v with the column
// element: 2 cell + triangle; u, v: parameters of the patch

const int BICUBIC_PATCH_ITERATIONS = 6;

void bicubicPatchEvaluate(GeometryRecord g, real u, real v, out rvec3 p, out rvec3 du, out rvec3 dv)
{
    real a = real(1.0) - u;
    real b = real(1.0) - v;
    rvec4 bu = rvec4(a * a * a, real(3.0) * u * a * a, real(3.0) * u * u * a, u * u * u);
    rvec4 bv = rvec4(b * b * b, real(3.0) * v * b * b, real(3.0) * v * v * b, v * v * v);
    rvec4 dbu = real(3.0) * rvec4(-a * a, a * (a - real(2.0) * u), u * (real(2.0) * a - u), u * u);
    rvec4 dbv = real(3.0) * rvec4(-b * b, b * (b - real(2.0) * v), v * (real(2.0) * b - v), v * v);
    p = rvec3(0);
    du = rvec3(0);
    dv = rvec3(0);
    for ( int i = 0; i < 4; i++ ) {
        rvec3 row = rvec3(0);
        rvec3 rowDerivative = rvec3(0);
        for ( int j = 0; j < 4; j++ ) {
            rvec3 control = readNumbers3(g.number + 3 * (4 * i + j));
            row += bv[j] * control;
            rowDerivative += dbv[j] * control;
        }
        p += bu[i] * row;
        du += dbu[i] * row;
        dv += bu[i] * rowDerivative;
    }
}

// Newton iteration of S(u, v) = o + t d; false when it does not converge
bool bicubicPatchRefine(GeometryRecord g, rvec3 o, rvec3 d, inout real u, inout real v, inout real t)
{
    const real tolerance = max(real(1.0e-12LF), real(64.0) * REAL_EPSILON);
    for ( int i = 0; i < BICUBIC_PATCH_ITERATIONS; i++ ) {
        rvec3 p;
        rvec3 du;
        rvec3 dv;
        bicubicPatchEvaluate(g, u, v, p, du, dv);
        rvec3 f = p - (o + t * d);
        rvec3 h = cross(dv, d);
        real determinant = dot(du, h);
        if ( abs(determinant) < real(1.0e-30LF) ) return false;
        rvec3 q = cross(du, f);
        real deltaU = dot(f, h) / determinant;
        real deltaV = dot(d, q) / determinant;
        u -= deltaU;
        v -= deltaV;
        t -= dot(dv, q) / determinant;
        real delta = abs(deltaU) + abs(deltaV);
        // Also false for a NaN
        if ( !(delta < real(1.0e6)) ) return false;
        if ( delta < tolerance ) return true;
    }
    return false;
}

// Triangle 0 or 1 of a cell. It is the first approximation only: it may be on
// the other side of `best` than the surface
bool bicubicPatchTriangle(GeometryRecord g, int cell, int triangle, rvec3 o, rvec3 d, real tMin, real best,
    inout GeometryHit hit)
{
    int n = integers[g.integer];
    int i = cell / n;
    int j = cell - i * n;
    int grid = g.number + 48;
    int corner = grid + 3 * (i * (n + 1) + j);
    int far = corner + 3 * (n + 2);
    rvec3 c0 = readNumbers3(corner);
    rvec3 e1 = readNumbers3(triangle == 0 ? corner + 3 : far) - c0;
    rvec3 e2 = readNumbers3(triangle == 0 ? far : far - 3) - c0;
    rvec3 h = cross(d, e2);
    real determinant = dot(e1, h);
    if ( determinant == real(0) ) return false;
    real f = real(1.0) / determinant;
    rvec3 s = o - c0;
    const real tolerance = max(real(1.0e-9LF), real(8.0) * REAL_EPSILON);
    real b1 = f * dot(s, h);
    if ( b1 < -tolerance || b1 > real(1.0) + tolerance ) return false;
    rvec3 q = cross(s, e1);
    real b2 = f * dot(d, q);
    if ( b2 < -tolerance || b1 + b2 > real(1.0) + tolerance ) return false;
    real t = f * dot(e2, q);
    if ( !(t > real(0)) ) return false;

    real size = real(1.0) / real(n);
    b1 = max(b1, real(0));
    b2 = max(b2, real(0));
    real u = size * (real(i) + (triangle == 0 ? b2 : b1 + b2));
    real v = size * (real(j) + (triangle == 0 ? b1 + b2 : b1));
    rvec3 refined = rvec3(u, v, t);
    if ( bicubicPatchRefine(g, o, d, refined.x, refined.y, refined.z) &&
         refined.x >= size * real(i - 1) && refined.x <= size * real(i + 2) &&
         refined.y >= size * real(j - 1) && refined.y <= size * real(j + 2) ) {
        u = refined.x;
        v = refined.y;
        t = refined.z;
    }
    if ( !(t > tMin && t < best) ) return false;
    hit.t = t;
    hit.u = clamp(u, real(0), real(1));
    hit.v = clamp(v, real(0), real(1));
    hit.element = 2 * cell + triangle;
    return true;
}

bool bicubicPatchTraverse(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, bool anyHit,
    inout GeometryHit hit)
{
    int stack[HIERARCHY_STACK_SIZE];
    int stackSize = 0;
    int node = g.node;
    rvec3 inverse = inverseDirection(d);
    real best = tMax;
    bool found = false;
    if ( enterNode(node, o, inverse, real(0), best) == REAL_MAX ) return false;
    while ( true ) {
        int count = hierarchyNodes[node].count;
        int first = hierarchyNodes[node].leftOrFirst;
        if ( count > 0 ) {
            for ( int i = 2 * first; i < 2 * (first + count); i++ ) {
                if ( bicubicPatchTriangle(g, integers[g.integer + 1 + i / 2], i & 1, o, d, tMin, best, hit) ) {
                    if ( anyHit ) return true;
                    found = true;
                    best = hit.t;
                }
            }
        }
        else {
            real a = enterNode(first, o, inverse, real(0), best);
            real b = enterNode(first + 1, o, inverse, real(0), best);
            int near = b < a ? first + 1 : first;
            if ( min(a, b) < REAL_MAX ) {
                if ( max(a, b) < REAL_MAX && stackSize < HIERARCHY_STACK_SIZE ) stack[stackSize++] = 2 * first + 1 - near;
                node = near;
                continue;
            }
        }
        do {
            if ( stackSize == 0 ) return found;
            node = stack[--stackSize];
        } while ( enterNode(node, o, inverse, real(0), best) == REAL_MAX );
    }
    return found;
}

bool bicubicPatchIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    return bicubicPatchTraverse(g, o, d, tMin, tMax, false, hit);
}

bool bicubicPatchIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    GeometryHit hit;
    return bicubicPatchTraverse(g, o, d, tMin, tMax, true, hit);
}

void bicubicPatchSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    rvec3 p;
    rvec3 du;
    rvec3 dv;
    bicubicPatchEvaluate(g, hit.u, hit.v, p, du, dv);
    rvec3 n = cross(du, dv);
    real squaredDu = dot(du, du);
    real squaredDv = dot(dv, dv);
    // Where a side of the patch collapses to a point, one of the derivatives
    // is only rounding: the normal of the triangle
    if ( length(n) <= max(real(1.0e-12LF), real(8.0) * REAL_EPSILON * max(squaredDu, squaredDv)) ) {
        int cells = integers[g.integer];
        int cell = hit.element / 2;
        int corner = g.number + 48 + 3 * (cell + cell / cells);
        int far = corner + 3 * (cells + 2);
        bool isFirst = (hit.element & 1) == 0;
        rvec3 c0 = readNumbers3(corner);
        n = cross(readNumbers3(isFirst ? corner + 3 : far) - c0, readNumbers3(isFirst ? far : far - 3) - c0);
    }
    n = normalize(n);
    detail.normal = dot(n, d) > real(0) ? -n : n;
    detail.tangent = normalize(sqrt(squaredDu) <= real(1.0e-12LF) ? dv : du);
    detail.u = hit.u;
    detail.v = hit.v;
}

#endif
