#ifndef PLANAR_FACE_RAY_QUERIES_GLSL
#define PLANAR_FACE_RAY_QUERIES_GLSL

#include "geometry/planarFaces.glsl"

// The ray queries of planarFaceHierarchy.glsl with the ray tracing hardware,
// for a stage compiled with HARDWARE_RAYS, which enables GL_EXT_ray_query. The
// acceleration structure (VulkanPlanarFaceAccelerationStructure) has one box
// for each face, whose primitive index is the face in the table. The hardware
// walks a single precision copy of the ray and proposes the boxes along it;
// the faces are tested with faceHit, in the precision of the shader, as in
// the compute variant: triangles of the hardware would change the hits and
// their parameters. Only the order of the tests changes: on a tie at the
// same distance the face later in the table wins, where the hierarchy of the
// compute variant takes the one it visits last.

// The binding of the structure, in GEOMETRY_SET: the program may define it
#ifndef PLANAR_FACE_STRUCTURE_BINDING
#define PLANAR_FACE_STRUCTURE_BINDING 15
#endif

layout(set = GEOMETRY_SET, binding = PLANAR_FACE_STRUCTURE_BINDING) uniform accelerationStructureEXT faceStructure;

// The largest finite single precision number
const float RAY_QUERY_FAR = 3.4028235e38;

// Whether a face is one of the excluded ones (-1 for none)
bool faceExcluded(int face, ivec3 excluded)
{
    return face == excluded.x || face == excluded.y || face == excluded.z;
}

// A single precision distance not below t >= 0, for the interval of the
// hardware
float rayQueryUpperDistance(real t)
{
    if ( !(t < real(RAY_QUERY_FAR)) ) {
        return RAY_QUERY_FAR;
    }
    float value = float(t);
    if ( real(value) < t ) {
        value = uintBitsToFloat(floatBitsToUint(value) + 1u);
    }
    return value;
}

// A single precision distance not above t >= 0
float rayQueryLowerDistance(real t)
{
    float value = float(min(t, real(RAY_QUERY_FAR)));
    if ( real(value) > t && value > 0.0 ) {
        value = uintBitsToFloat(floatBitsToUint(value) - 1u);
    }
    return value;
}

// faceHierarchyAnyHitExcluding of planarFaceHierarchy.glsl
bool faceHierarchyAnyHitExcluding(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax,
    ivec3 excluded)
{
    if ( !(tMax >= tMin) ) {
        return false;
    }
    rayQueryEXT query;
    rayQueryInitializeEXT(query, faceStructure, gl_RayFlagsNoneEXT, 0xFF, vec3(o), rayQueryLowerDistance(tMin),
        vec3(d), rayQueryUpperDistance(tMax));
    FaceHit hit;
    bool found = false;
    while ( rayQueryProceedEXT(query) ) {
        int face = rayQueryGetIntersectionPrimitiveIndexEXT(query, false);
        if ( !faceExcluded(face, excluded) && faceHit(face, o, d, acceptFront, acceptBack, tMin, tMax, hit) ) {
            found = true;
            rayQueryTerminateEXT(query);
        }
    }
    return found;
}

bool faceHierarchyAnyHit(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax)
{
    return faceHierarchyAnyHitExcluding(o, d, acceptFront, acceptBack, tMin, tMax, ivec3(-1));
}

// faceHierarchyClosestHitExcluding of planarFaceHierarchy.glsl. Each better hit
// shortens the interval of the hardware to a distance not below it.
bool faceHierarchyClosestHitExcluding(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax,
    ivec3 excluded, out FaceHit hit)
{
    hit.face = -1;
    if ( !(tMax >= tMin) ) {
        return false;
    }
    real bestT = tMax;
    rayQueryEXT query;
    rayQueryInitializeEXT(query, faceStructure, gl_RayFlagsNoneEXT, 0xFF, vec3(o), rayQueryLowerDistance(tMin),
        vec3(d), rayQueryUpperDistance(tMax));
    FaceHit candidate;
    while ( rayQueryProceedEXT(query) ) {
        int face = rayQueryGetIntersectionPrimitiveIndexEXT(query, false);
        if ( faceExcluded(face, excluded) || !faceHit(face, o, d, acceptFront, acceptBack, tMin, bestT, candidate) ) {
            continue;
        }
        if ( hit.face >= 0 && candidate.t == bestT && candidate.face < hit.face ) {
            continue;
        }
        hit = candidate;
        bestT = candidate.t;
        rayQueryGenerateIntersectionEXT(query, rayQueryUpperDistance(bestT));
    }
    return hit.face >= 0;
}

bool faceHierarchyClosestHit(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax,
    out FaceHit hit)
{
    return faceHierarchyClosestHitExcluding(o, d, acceptFront, acceptBack, tMin, tMax, ivec3(-1), hit);
}

#endif
