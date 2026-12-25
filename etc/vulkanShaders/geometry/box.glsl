#ifndef BOX_GLSL
#define BOX_GLSL

#include "geometry/geometryTables.glsl"

// `Box`: minimum and maximum corners.
// numbers: minimum x, y, z, maximum x, y, z
// element: the face, 1 to 6 for +Z, -Z, +Y, -Y, +X and -X, as `Box::planeNormal`

int boxFace(int axis, bool positive)
{
    return (axis == 2 ? 1 : axis == 1 ? 3 : 5) + (positive ? 0 : 1);
}

bool boxClip(GeometryRecord g, rvec3 o, rvec3 d, out real entry, out real exit, out int entryFace, out int exitFace)
{
    entry = -REAL_MAX;
    exit = REAL_MAX;
    entryFace = 0;
    exitFace = 0;
    // From Z to X: at an edge the first face of `Box` wins
    for ( int axis = 2; axis >= 0; axis-- ) {
        real minimum = numbers[g.number + axis];
        real maximum = numbers[g.number + 3 + axis];
        if ( d[axis] == real(0) ) {
            if ( o[axis] < minimum || o[axis] > maximum ) return false;
            continue;
        }
        bool forward = d[axis] > real(0);
        real a = ((forward ? minimum : maximum) - o[axis]) / d[axis];
        real b = ((forward ? maximum : minimum) - o[axis]) / d[axis];
        if ( a > entry ) {
            entry = a;
            entryFace = boxFace(axis, !forward);
        }
        if ( b < exit ) {
            exit = b;
            exitFace = boxFace(axis, forward);
        }
    }
    return entry <= exit;
}

bool boxIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    real entry;
    real exit;
    int entryFace;
    int exitFace;
    if ( !boxClip(g, o, d, entry, exit, entryFace, exitFace) ) return false;
    bool atEntry = entry > tMin;
    real t = atEntry ? entry : exit;
    if ( !(t > tMin && t < tMax) ) return false;
    hit.t = t;
    hit.element = atEntry ? entryFace : exitFace;
    return true;
}

bool boxIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    GeometryHit hit;
    return boxIntersectClosest(g, o, d, tMin, tMax, hit);
}

bool boxCollectCrossings(GeometryRecord g, rvec3 o, rvec3 d, real tMin)
{
    real entry;
    real exit;
    int entryFace;
    int exitFace;
    if ( !boxClip(g, o, d, entry, exit, entryFace, exitFace) || entry == exit ) return false;
    if ( entry >= tMin ) addCrossing(entry, entryFace, true);
    if ( exit >= tMin ) addCrossing(exit, exitFace, false);
    return entry < tMin && exit >= tMin;
}

int boxClassify(GeometryRecord g, rvec3 p)
{
    rvec3 minimum = readNumbers3(g.number);
    rvec3 maximum = readNumbers3(g.number + 3);
    if ( any(lessThan(p, minimum)) || any(greaterThan(p, maximum)) ) return CLASSIFY_OUTSIDE;
    return any(equal(p, minimum)) || any(equal(p, maximum)) ? CLASSIFY_BOUNDARY : CLASSIFY_INSIDE;
}

void boxSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    // `Box::doExtraInformation` gives no texture coordinates: they stay as they are
    switch ( hit.element ) {
      case 1: detail.normal = rvec3(0, 0, 1); detail.tangent = rvec3(0, 1, 0); break;
      case 2: detail.normal = rvec3(0, 0, -1); detail.tangent = rvec3(0, 1, 0); break;
      case 3: detail.normal = rvec3(0, 1, 0); detail.tangent = rvec3(-1, 0, 0); break;
      case 4: detail.normal = rvec3(0, -1, 0); detail.tangent = rvec3(1, 0, 0); break;
      case 5: detail.normal = rvec3(1, 0, 0); detail.tangent = rvec3(0, 1, 0); break;
      default: detail.normal = rvec3(-1, 0, 0); detail.tangent = rvec3(0, -1, 0); break;
    }
}

#endif
