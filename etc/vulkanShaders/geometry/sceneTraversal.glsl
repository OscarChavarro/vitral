#ifndef SCENE_TRAVERSAL_GLSL
#define SCENE_TRAVERSAL_GLSL

#include "geometry/body.glsl"

// Queries over all the bodies of a scene with the software hierarchy, for
// devices without ray tracing: the answers of `SceneRayQuery`.
//
// Header of the scene, from integers[0]: number of bodies, root of the
// hierarchy of the bounded ones in hierarchyNodes[] (-1 without them), place
// and number of the bodies without bounds, which are tested one by one.
// The leaves of the hierarchy are ranges of integers[] with body indices.

// An includer may define who tests a body, with other functions that have the
// parameters of the ones of `body.glsl` (see `sdf/raymarching.glsl`).

#ifndef BODY_INTERSECT_CLOSEST
#define BODY_INTERSECT_CLOSEST bodyIntersectClosest
#define BODY_INTERSECT_ANY bodyIntersectAny
#endif

const int SCENE_BODY_COUNT = 0;
const int SCENE_ROOT = 1;
const int SCENE_UNBOUNDED = 2;
const int SCENE_UNBOUNDED_COUNT = 3;

// Of several bodies at one distance, the first one of the scene
void testBody(int body, rvec3 o, rvec3 d, real tMin, inout real best, inout bool found, inout BodyHit hit)
{
    BodyHit candidate;
    if ( !BODY_INTERSECT_CLOSEST(body, o, d, tMin, best, candidate) ) return;
    best = candidate.hit.t;
    found = true;
    hit = candidate;
}

bool sceneIntersectClosest(rvec3 o, rvec3 d, real tMin, real tMax, inout BodyHit hit)
{
    real best = tMax;
    bool found = false;
    rvec3 inverse = inverseDirection(d);
    int stack[HIERARCHY_STACK_SIZE];
    int stackSize = 0;
    if ( integers[SCENE_ROOT] >= 0 ) stack[stackSize++] = integers[SCENE_ROOT];
    // The bodies without bounds are one more leaf, the first one. All the
    // leaves are tested from here: the drivers expand each call, with all the
    // geometries inside.
    int first = integers[SCENE_UNBOUNDED];
    int end = first + integers[SCENE_UNBOUNDED_COUNT];
    while ( true ) {
        for ( int i = first; i < end; i++ ) {
            testBody(integers[i], o, d, tMin, best, found, hit);
        }
        int node = -1;
        while ( node < 0 ) {
            if ( stackSize == 0 ) return found;
            node = stack[--stackSize];
            if ( enterNode(node, o, inverse, tMin, best) == REAL_MAX ) node = -1;
            while ( node >= 0 && hierarchyNodes[node].count == 0 ) {
                int child = hierarchyNodes[node].leftOrFirst;
                real a = enterNode(child, o, inverse, tMin, best);
                real b = enterNode(child + 1, o, inverse, tMin, best);
                int near = b < a ? child + 1 : child;
                if ( max(a, b) < REAL_MAX && stackSize < HIERARCHY_STACK_SIZE ) {
                    stack[stackSize++] = 2 * child + 1 - near;
                }
                node = min(a, b) < REAL_MAX ? near : -1;
            }
        }
        first = hierarchyNodes[node].leftOrFirst;
        end = first + hierarchyNodes[node].count;
    }
    return found;
}

#endif
