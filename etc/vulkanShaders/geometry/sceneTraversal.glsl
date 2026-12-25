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

const int SCENE_BODY_COUNT = 0;
const int SCENE_ROOT = 1;
const int SCENE_UNBOUNDED = 2;
const int SCENE_UNBOUNDED_COUNT = 3;

// Of several bodies at one distance, the first one of the scene
void testBody(int body, rvec3 o, rvec3 d, real tMin, inout real best, inout bool found, inout BodyHit hit)
{
    BodyHit candidate;
    if ( !bodyIntersectClosest(body, o, d, tMin, best, candidate) ) return;
    best = candidate.hit.t;
    found = true;
    hit = candidate;
}

bool sceneIntersectClosest(rvec3 o, rvec3 d, real tMin, real tMax, inout BodyHit hit)
{
    real best = tMax;
    bool found = false;
    int unbounded = integers[SCENE_UNBOUNDED];
    int unboundedEnd = unbounded + integers[SCENE_UNBOUNDED_COUNT];
    for ( int i = unbounded; i < unboundedEnd; i++ ) {
        testBody(integers[i], o, d, tMin, best, found, hit);
    }
    int node = integers[SCENE_ROOT];
    if ( node < 0 ) return found;
    rvec3 inverse = inverseDirection(d);
    if ( enterNode(node, o, inverse, tMin, best) == REAL_MAX ) return found;
    int stack[HIERARCHY_STACK_SIZE];
    int stackSize = 0;
    while ( true ) {
        int count = hierarchyNodes[node].count;
        int first = hierarchyNodes[node].leftOrFirst;
        if ( count > 0 ) {
            for ( int i = first; i < first + count; i++ ) {
                testBody(integers[i], o, d, tMin, best, found, hit);
            }
        }
        else {
            real a = enterNode(first, o, inverse, tMin, best);
            real b = enterNode(first + 1, o, inverse, tMin, best);
            int near = b < a ? first + 1 : first;
            if ( min(a, b) < REAL_MAX ) {
                if ( max(a, b) < REAL_MAX && stackSize < HIERARCHY_STACK_SIZE ) {
                    stack[stackSize++] = 2 * first + 1 - near;
                }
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

#endif
