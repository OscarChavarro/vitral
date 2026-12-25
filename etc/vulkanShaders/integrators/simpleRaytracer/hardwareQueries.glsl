#ifndef HARDWARE_QUERIES_GLSL
#define HARDWARE_QUERIES_GLSL

#include "integrators/simpleRaytracer/softwareQueries.glsl"
#include "integrators/simpleRaytracer/hardwareRays.glsl"

// The two questions of the integrator, answered with the acceleration
// structure of the device for the bodies that have bounds

layout(set = 0, binding = 11) uniform accelerationStructureEXT accelerationStructure;
layout(location = 0) rayPayloadEXT ClosestPayload closestPayload;
layout(location = 1) rayPayloadEXT ShadowPayload shadowPayload;

bool hardwareClosestHit(rvec3 o, rvec3 d, real tMin, inout BodyHit hit)
{
    real best = REAL_MAX;
    bool found = false;
    int unbounded = integers[SCENE_UNBOUNDED];
    int end = unbounded + integers[SCENE_UNBOUNDED_COUNT];
    for ( int i = unbounded; i < end; i++ ) {
        testBody(integers[i], o, d, tMin, best, found, hit);
    }
    if ( integers[SCENE_ROOT] < 0 || !(best > tMin) ) return found;
    traceRayEXT(accelerationStructure, gl_RayFlagsOpaqueEXT, 0xFF, 0, 0, MISS_CLOSEST, o, tMin, d, best, 0);
    if ( closestPayload.body < 0 ) return found;
    hit.hit.t = closestPayload.parameters.x;
    hit.hit.u = closestPayload.parameters.y;
    hit.hit.v = closestPayload.parameters.z;
    hit.hit.element = closestPayload.element;
    hit.body = closestPayload.body;
    unpackLeaf(closestPayload.leaf, hit);
    return true;
}

real hardwareTransmittance(rvec3 o, rvec3 d, real tMin, real tMax)
{
    if ( !(tMax > tMin) ) return real(1.0);
    real factor = real(1.0);
    if ( integers[SCENE_ROOT] >= 0 ) {
        shadowPayload.factor = 1.0;
        shadowPayload.visible = 0;
        shadowPayload.count = 0;
        traceRayEXT(accelerationStructure,
            gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT,
            MASK_OPAQUE, 0, 0, MISS_SHADOW, o, tMin, d, tMax, 1);
        if ( shadowPayload.visible == 0 ) return real(0);
        // The any hit shaders ignore every hit, after counting its body
        traceRayEXT(accelerationStructure, gl_RayFlagsNoOpaqueEXT | gl_RayFlagsSkipClosestHitShaderEXT,
            MASK_TRANSMISSIVE, 0, 0, MISS_SHADOW, o, tMin, d, tMax, 1);
        if ( shadowPayload.count > SHADOW_MAXIMUM_BODIES ) return transmittance(o, d, tMin, tMax);
        factor = shadowPayload.factor;
    }
    int unbounded = integers[SCENE_UNBOUNDED];
    int end = unbounded + integers[SCENE_UNBOUNDED_COUNT];
    for ( int i = unbounded; i < end && factor > real(0); i++ ) {
        factor *= bodyTransmission(integers[i], o, d, tMin, tMax);
    }
    return factor;
}

#endif
