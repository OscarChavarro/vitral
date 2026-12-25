// Parametric mode, primitive type "infinitePlane": the GLSL counterpart of
// vitral InfinitePlane (vsdk/toolkit/environment/geometry/surface/
// InfinitePlane): the plane a x + b y + c z + d = 0 of its local coordinates,
// placed in the world by its SimpleBody (simpleBody.glsl). Two sided, as the
// mesh triangles; the normal is (a, b, c) normalized on both sides, as
// InfinitePlane::doExtraInformation. Included by parametricIntersect.comp,
// which runs all the primitive types over a queue of rays in one dispatch.
#ifndef PARAMETRIC_INFINITE_PLANE_GLSL
#define PARAMETRIC_INFINITE_PLANE_GLSL

#include "parametricCommon.glsl"
#include "simpleBody.glsl"

// ComputeInfinitePlane: inverse placement, InfinitePlane coefficients,
// material index and hit group of its instance
struct InfinitePlane
{
  vec4  inverse[3];
  float a;
  float b;
  float c;
  float d;
  int   material;
  int   hitGroup;
  int   unused0;
  int   unused1;
};

// clang-format off
layout(set = 0, binding = PARAMETRIC_BINDING_INFINITE_PLANES, std430) readonly buffer InfinitePlanes_ { InfinitePlane infinitePlanes[]; };
// clang-format on

// InfinitePlane::intersectionDepth without the arithmetic checks
// (checkArithmetic false): the depth of a plane from its signed numerator and
// directional denominator, a hit when inside [minT, maxT]
int infinitePlaneIntersectionDepth(float numerator, float denominator, float parallelTolerance, float minT, float maxT,
                                   out float depth)
{
  depth = 0.0;
  const bool parallel =
      parallelTolerance == 0.0 ? denominator == 0.0 : denominator < parallelTolerance && denominator > -parallelTolerance;
  if(parallel)
  {
    return RAY_FIRST_HIT_STATUS_MISS;
  }
  depth = numerator / denominator;
  return depth >= minT && depth <= maxT ? RAY_FIRST_HIT_STATUS_HIT : RAY_FIRST_HIT_STATUS_MISS;
}

// InfinitePlane::surfaceNormal
vec3 infinitePlaneSurfaceNormal(InfinitePlane plane)
{
  return normalize(vec3(plane.a, plane.b, plane.c));
}

// InfinitePlane::queryFirstHit in local coordinates (evaluateRay; the host
// validates the records, see VulkanParametricSceneRenderer)
int infinitePlaneQueryFirstHit(InfinitePlane plane, vec3 origin, vec3 direction, RayCrossingQuery query, out float depth)
{
  const vec3  normal      = vec3(plane.a, plane.b, plane.c);
  const float numerator   = -(dot(normal, origin) + plane.d);
  const float denominator = dot(normal, direction);
  return infinitePlaneIntersectionDepth(numerator, denominator, 0.0, query.minT, query.maxT, depth);
}

// First hit with every plane of the buffer inside the world query: a hit
// shrinks query.maxT and replaces the hit record. Shadow rays (any hit) stop
// at the first one.
void infinitePlanesQueryFirstHit(vec3 origin, vec3 direction, inout RayCrossingQuery query, inout ParametricHit hit)
{
  int closest = -1;
  for(int i = 0; i < pc.primitiveCounts.y; i++)
  {
    const InfinitePlane plane = infinitePlanes[i];
    vec3                localOrigin;
    vec3                localDirection;
    float               directionLength;
    if(!simpleBodyLocalRay(plane.inverse, origin, direction, localOrigin, localDirection, directionLength))
    {
      continue;
    }
    float localT;
    if(infinitePlaneQueryFirstHit(plane, localOrigin, localDirection, simpleBodyLocalQuery(query, directionLength), localT)
       != RAY_FIRST_HIT_STATUS_HIT)
    {
      continue;
    }
    query.maxT = localT / directionLength;
    closest    = i;
    if(parametricIsAnyHit())
    {
      break;
    }
  }
  if(closest >= 0)
  {
    const InfinitePlane plane = infinitePlanes[closest];
    hit = parametricMakeHit(query.maxT, simpleBodyWorldNormal(plane.inverse, infinitePlaneSurfaceNormal(plane)),
                            plane.material, plane.hitGroup);
  }
}

#endif
