#ifndef PLANAR_FACE_HIERARCHY_GLSL
#define PLANAR_FACE_HIERARCHY_GLSL

#ifdef HARDWARE_RAYS

// The same queries with the ray tracing hardware
#include "geometry/planarFaceRayQueries.glsl"

#else

#include "geometry/planarFaces.glsl"

// Ray queries over the faces of planarFaces.glsl, through a binned SAH
// hierarchy ([WALD2007], BinnedSahHierarchy) whose root is node 0: a leaf is a
// range of faces of the table, which is in the order of the leaves. The caller
// pads the boxes of the faces; addHierarchy rounds them outward to float.
//
// At the same distance the face that is visited last wins. This rule is of
// this module: sceneTraversal.glsl keeps the first body.

// Deeper than BinnedSahHierarchy::MAXIMUM_DEPTH plus one: a visit pushes two
// children and pops one
const int FACE_HIERARCHY_STACK_SIZE = 64;

// Whether a face is one of the excluded ones (-1 for none): the faces that a
// ray leaves
bool faceExcluded(int face, ivec3 excluded)
{
    return face == excluded.x || face == excluded.y || face == excluded.z;
}

// Whether the ray hits any face on an accepted side with tMin <= t <= tMax,
// other than the excluded ones: PlanarFaceTable::rangeHit with `anyHit`
bool faceHierarchyAnyHitExcluding(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax,
    ivec3 excluded)
{
    rvec3 inverse = inverseDirection(d);
    int stack[FACE_HIERARCHY_STACK_SIZE];
    int stackSize = 0;
    stack[stackSize++] = 0;
    FaceHit hit;
    while ( stackSize > 0 ) {
        int node = stack[--stackSize];
        if ( enterNode(node, o, inverse, tMin, tMax) == REAL_MAX ) {
            continue;
        }
        int first = hierarchyNodes[node].leftOrFirst;
        int count = hierarchyNodes[node].count;
        for ( int i = first; i < first + count; i++ ) {
            if ( !faceExcluded(i, excluded) && faceHit(i, o, d, acceptFront, acceptBack, tMin, tMax, hit) ) {
                return true;
            }
        }
        if ( count == 0 ) {
            stack[stackSize++] = first;
            stack[stackSize++] = first + 1;
        }
    }
    return false;
}

bool faceHierarchyAnyHit(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax)
{
    return faceHierarchyAnyHitExcluding(o, d, acceptFront, acceptBack, tMin, tMax, ivec3(-1));
}

// The nearest hit on an accepted side with tMin <= t <= tMax, other than the
// excluded faces (an excluded face does not shorten the ray):
// PlanarFaceTable::rangeHit in the order of BinnedSahTraversal::traverseNodes
// (the nearer child first, the right one on a tie)
bool faceHierarchyClosestHitExcluding(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax,
    ivec3 excluded, out FaceHit hit)
{
    hit.face = -1;
    rvec3 inverse = inverseDirection(d);
    real bestT = tMax;
    real rootDistance = enterNode(0, o, inverse, tMin, bestT);
    if ( rootDistance == REAL_MAX ) {
        return false;
    }
    int stack[FACE_HIERARCHY_STACK_SIZE];
    real distances[FACE_HIERARCHY_STACK_SIZE];
    int stackSize = 0;
    stack[stackSize] = 0;
    distances[stackSize] = rootDistance;
    stackSize++;
    while ( stackSize > 0 ) {
        stackSize--;
        if ( distances[stackSize] > bestT ) {
            continue;
        }
        int node = stack[stackSize];
        int first = hierarchyNodes[node].leftOrFirst;
        int count = hierarchyNodes[node].count;
        if ( count > 0 ) {
            for ( int i = first; i < first + count; i++ ) {
                if ( !faceExcluded(i, excluded) && faceHit(i, o, d, acceptFront, acceptBack, tMin, bestT, hit) ) {
                    bestT = hit.t;
                }
            }
            continue;
        }
        int left = first;
        int right = first + 1;
        real dl = enterNode(left, o, inverse, tMin, bestT);
        real dr = enterNode(right, o, inverse, tMin, bestT);
        if ( dl != REAL_MAX && dr != REAL_MAX && dl < dr ) {
            int swapNode = left;
            left = right;
            right = swapNode;
            real swapDistance = dl;
            dl = dr;
            dr = swapDistance;
        }
        if ( dl != REAL_MAX ) {
            stack[stackSize] = left;
            distances[stackSize] = dl;
            stackSize++;
        }
        if ( dr != REAL_MAX ) {
            stack[stackSize] = right;
            distances[stackSize] = dr;
            stackSize++;
        }
    }
    return hit.face >= 0;
}

bool faceHierarchyClosestHit(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax,
    out FaceHit hit)
{
    return faceHierarchyClosestHitExcluding(o, d, acceptFront, acceptBack, tMin, tMax, ivec3(-1), hit);
}

#endif

#endif
