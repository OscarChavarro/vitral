#ifndef TRIANGLE_MESH_GLSL
#define TRIANGLE_MESH_GLSL

#include "geometry/geometryTables.glsl"

// `TriangleMesh` and `TriangleMeshGroup`, whose meshes are numbered one after
// the other, and every surface that the CPU traces as triangles.
// integers: number of triangles n, then the triangle of each position of the
//     leaves of the hierarchy, then 1 when the normals are turned towards the
//     ray (`TriangleMesh`) or 0 when they are given as they are
// numbers: vertices of the triangle of each position (9 each); then, by
//     triangle, normals (9) and texture coordinates (6) of its vertices
// element: the triangle; u, v: barycentric coordinates of vertices 1 and 2

// [Moller Trumbore] as `Triangle::intersectRayCore`
bool triangleIntersect(rvec3 v0, rvec3 v1, rvec3 v2, rvec3 o, rvec3 d, out real t, out real u, out real v)
{
    rvec3 e1 = v1 - v0;
    rvec3 e2 = v2 - v0;
    rvec3 h = cross(d, e2);
    real determinant = dot(e1, h);
    t = real(0);
    u = real(0);
    v = real(0);
    if ( determinant == real(0) ) return false;
    real f = real(1.0) / determinant;
    rvec3 s = o - v0;
    u = f * dot(s, h);
    if ( u < real(0) || u > real(1) ) return false;
    rvec3 q = cross(s, e1);
    v = f * dot(d, q);
    if ( v < real(0) || u + v > real(1) ) return false;
    t = f * dot(e2, q);
    return true;
}

bool triangleMeshTraverse(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, bool anyHit,
    inout GeometryHit hit)
{
    int stack[HIERARCHY_STACK_SIZE];
    int stackSize = 0;
    int node = g.node;
    rvec3 inverse = inverseDirection(d);
    real best = tMax;
    bool found = false;
    if ( integers[g.integer] == 0 || enterNode(node, o, inverse, tMin, best) == REAL_MAX ) return false;
    while ( true ) {
        int count = hierarchyNodes[node].count;
        int first = hierarchyNodes[node].leftOrFirst;
        if ( count > 0 ) {
            for ( int i = first; i < first + count; i++ ) {
                int vertices = g.number + 9 * i;
                real t;
                real u;
                real v;
                if ( !triangleIntersect(readNumbers3(vertices), readNumbers3(vertices + 3),
                        readNumbers3(vertices + 6), o, d, t, u, v) || !(t > tMin) ) continue;
                int triangle = integers[g.integer + 1 + i];
                if ( t < best || (found && t == best && triangle < hit.element) ) {
                    if ( anyHit ) return true;
                    found = true;
                    best = t;
                    hit.t = t;
                    hit.u = u;
                    hit.v = v;
                    hit.element = triangle;
                }
            }
        }
        else {
            real a = enterNode(first, o, inverse, tMin, best);
            real b = enterNode(first + 1, o, inverse, tMin, best);
            int near = first;
            int far = first + 1;
            if ( b < a ) {
                near = first + 1;
                far = first;
                real swap = a;
                a = b;
                b = swap;
            }
            if ( a < REAL_MAX ) {
                if ( b < REAL_MAX && stackSize < HIERARCHY_STACK_SIZE ) stack[stackSize++] = far;
                node = near;
                continue;
            }
        }
        do {
            if ( stackSize == 0 ) return found;
            node = stack[--stackSize];
        } while ( enterNode(node, o, inverse, tMin, best) == REAL_MAX );
    }
    return found;
}

bool triangleMeshIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    return triangleMeshTraverse(g, o, d, tMin, tMax, false, hit);
}

bool triangleMeshIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    GeometryHit hit;
    return triangleMeshTraverse(g, o, d, tMin, tMax, true, hit);
}

void triangleMeshSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    int triangles = integers[g.integer];
    int normals = g.number + 9 * triangles + 9 * hit.element;
    int coordinates = g.number + 18 * triangles + 6 * hit.element;
    real w = real(1.0) - hit.u - hit.v;
    rvec3 n = normalize(w * readNumbers3(normals) + hit.u * readNumbers3(normals + 3) +
        hit.v * readNumbers3(normals + 6));
    detail.normal = integers[g.integer + 1 + integers[g.integer]] != 0 && dot(n, d) >= real(0) ? -n : n;
    detail.tangent = rvec3(0);
    detail.u = w * numbers[coordinates] + hit.u * numbers[coordinates + 2] + hit.v * numbers[coordinates + 4];
    detail.v = w * numbers[coordinates + 1] + hit.u * numbers[coordinates + 3] + hit.v * numbers[coordinates + 5];
}

#endif
