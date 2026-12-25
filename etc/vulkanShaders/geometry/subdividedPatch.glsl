#ifndef SUBDIVIDED_PATCH_GLSL
#define SUBDIVIDED_PATCH_GLSL

#include "geometry/triangleMesh.glsl"

// `SubdividedBezierPatch`: the flat triangles of its subdivision.
// The tables are those of `triangleMesh.glsl`, with other data in the place of
// the texture coordinates, that a patch does not have. Values of a triangle
// v1, v2, v3:
//   numbers: normals n1, n2, n3 of its vertices; then k, the normal of its
//       plane, and 0
// integers: the flag after the triangles is 1 for a smooth patch

// `SubdividedBezierPatch::POVRAY_MINIMUM_DEPTH`: the pieces of an adaptive
// subdivision overlap, and without it they would shadow themselves
const real SUBDIVIDED_PATCH_MINIMUM_DEPTH = real(0.001LF);

bool subdividedPatchIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    return triangleMeshTraverse(g, o, d, max(tMin, SUBDIVIDED_PATCH_MINIMUM_DEPTH), tMax, false, hit);
}

bool subdividedPatchIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    GeometryHit hit;
    return triangleMeshTraverse(g, o, d, max(tMin, SUBDIVIDED_PATCH_MINIMUM_DEPTH), tMax, true, hit);
}

void subdividedPatchSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    int triangles = integers[g.integer];
    int data = g.number + 18 * triangles + 6 * hit.element;
    rvec3 plane = readNumbers3(data + 1);
    detail.normal = plane;
    if ( integers[g.integer + 1 + triangles] == 0 ) return;

    // The interpolation of the PovRay smooth patch. With s the distance from
    // v1 to the hit relative to the one from v1 to the opposite edge, it takes
    // t = 1/s + (v1 - v2)/(v3 - v2) as the place on that edge (in the
    // coordinate where the edge is longest: k is the second term), and
    // interpolates with s and t. Products of s and t are expanded, so that
    // nothing is divided by s
    int normals = g.number + 9 * triangles + 9 * hit.element;
    rvec3 n1 = readNumbers3(normals);
    rvec3 n2 = readNumbers3(normals + 3);
    rvec3 n3 = readNumbers3(normals + 6);
    real s = hit.u + hit.v;
    rvec3 n = n1;
    if ( s >= real(1.0e-10LF) ) {
        n += s * (n2 - n1) + (real(1.0) + numbers[data] * s) * (n3 - n2);
    }
    real size = length(n);
    if ( size > real(0) ) detail.normal = dot(n, plane) < real(0) ? -n / size : n / size;
}

#endif
