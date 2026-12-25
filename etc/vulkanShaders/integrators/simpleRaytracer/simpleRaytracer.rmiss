#version 460
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_ray_tracing : require

// variant: shadow SHADOW_RAY

#include "geometry/body.glsl"
#include "integrators/simpleRaytracer/hardwareRays.glsl"

#ifdef SHADOW_RAY
layout(location = 1) rayPayloadInEXT ShadowPayload payload;

void main()
{
    payload.visible = 1;
}
#else
layout(location = 0) rayPayloadInEXT ClosestPayload payload;

void main()
{
    payload.body = -1;
}
#endif
