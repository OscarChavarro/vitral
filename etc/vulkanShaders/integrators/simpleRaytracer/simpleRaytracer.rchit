#version 460
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_ray_tracing : require

// variant: solid SOLID_BODY

#include "geometry/body.glsl"
#include "geometry/triangleMesh.glsl"
#include "integrators/simpleRaytracer/hardwareRays.glsl"

layout(location = 0) rayPayloadInEXT ClosestPayload payload;

#ifdef SOLID_BODY
hitAttributeEXT SolidHit solidHit;

void main()
{
    payload.parameters = vec3(gl_HitTEXT, solidHit.parameters);
    payload.element = solidHit.element;
    payload.body = gl_PrimitiveID;
    payload.leaf = solidHit.leaf;
}
#else
hitAttributeEXT vec2 barycentrics;

void main()
{
    payload.parameters = vec3(gl_HitTEXT, barycentrics);
    payload.body = gl_InstanceCustomIndexEXT;
    payload.leaf = 0;
    BodyRecord record = bodyRecords[payload.body];
    GeometryRecord g = geometryRecords[record.geometry];
    payload.element = integers[g.integer + 1 + gl_PrimitiveID];

    // The device chooses the triangle; the numbers of the hit are the ones
    // of the module, unless it misses by rounding at an edge
    rvec3 localOrigin;
    rvec3 localDirection;
    real size = toLocalRay(record.placement, gl_WorldRayOriginEXT, gl_WorldRayDirectionEXT, localOrigin,
        localDirection);
    int vertices = g.number + 9 * gl_PrimitiveID;
    vec3 hit;
    if ( triangleIntersect(readNumbers3(vertices), readNumbers3(vertices + 3), readNumbers3(vertices + 6),
             localOrigin, localDirection, hit.x, hit.y, hit.z) ) {
        payload.parameters = vec3(hit.x / size, hit.yz);
    }
}
#endif
