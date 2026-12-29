#ifndef SOFTWARE_QUERIES_GLSL
#define SOFTWARE_QUERIES_GLSL

#include "geometry/sceneTraversal.glsl"
#include "integrators/simpleRaytracer/shadingTables.glsl"

// The two questions of the integrator, answered with the software hierarchy

bool closestHit(rvec3 o, rvec3 d, real tMin, inout BodyHit hit)
{
    return sceneIntersectClosest(o, d, tMin, REAL_MAX, hit);
}

// What a body lets through; each one counts once, whatever the times that
// the ray crosses it
real bodyTransmission(int body, rvec3 o, rvec3 d, real tMin, real tMax)
{
    if ( !BODY_INTERSECT_ANY(body, o, d, tMin, tMax) ) return real(1.0);
    return max(real(0),
        shadingNumbers[materialNumbers(bodyRecords[body].appearance) + MATERIAL_REFRACTION]);
}

real transmittance(rvec3 o, rvec3 d, real tMin, real tMax)
{
    real factor = real(1.0);
    int unbounded = integers[SCENE_UNBOUNDED];
    int unboundedEnd = unbounded + integers[SCENE_UNBOUNDED_COUNT];
    int node = integers[SCENE_ROOT];
    rvec3 inverse = inverseDirection(d);
    int stack[HIERARCHY_STACK_SIZE];
    int stackSize = 0;
    if ( node >= 0 && enterNode(node, o, inverse, tMin, tMax) == REAL_MAX ) node = -1;
    while ( true ) {
        // The bodies without bounds are one more leaf, the last one
        int first = unbounded;
        int end = unboundedEnd;
        if ( node >= 0 ) {
            first = hierarchyNodes[node].leftOrFirst;
            int count = hierarchyNodes[node].count;
            if ( count == 0 ) {
                bool a = enterNode(first, o, inverse, tMin, tMax) < REAL_MAX;
                bool b = enterNode(first + 1, o, inverse, tMin, tMax) < REAL_MAX;
                if ( a && b && stackSize < HIERARCHY_STACK_SIZE ) stack[stackSize++] = first + 1;
                if ( a || b ) {
                    node = a ? first : first + 1;
                    continue;
                }
            }
            end = first + count;
        }
        for ( int i = first; i < end; i++ ) {
            factor *= bodyTransmission(integers[i], o, d, tMin, tMax);
            if ( factor <= real(0) ) return factor;
        }
        if ( node < 0 ) return factor;
        node = stackSize > 0 ? stack[--stackSize] : -1;
    }
    return factor;
}

#endif
