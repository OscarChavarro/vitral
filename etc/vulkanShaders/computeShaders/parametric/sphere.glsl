// Parametric mode, primitive type "sphere": the GLSL counterpart of vitral
// Sphere (vsdk/toolkit/environment/geometry/volume/Sphere): a sphere of
// radius `radius` centered at the origin of its local coordinates, placed in
// the world by its SimpleBody (simpleBody.glsl). Included by
// parametricIntersect.comp, which runs all the primitive types over a queue
// of rays in one dispatch (as a ray tracing pipeline links the intersection
// shaders of every geometry).
#ifndef PARAMETRIC_SPHERE_GLSL
#define PARAMETRIC_SPHERE_GLSL

#include "parametricCommon.glsl"
#include "simpleBody.glsl"

// ComputeSphere: inverse placement, Sphere radius and radiusSquared,
// material index and hit group of its instance
struct Sphere
{
  vec4  inverse[3];
  float radius;
  float radiusSquared;
  int   material;
  int   hitGroup;
};

// clang-format off
layout(set = 0, binding = PARAMETRIC_BINDING_SPHERES, std430) readonly buffer Spheres_ { Sphere spheres[]; };
// clang-format on

// Sphere::intersectionRoots: zero, one or two roots in increasing order,
// inside the query interval (a single valid root is returned as both)
int sphereIntersectionRoots(vec3 p, vec3 d, float radius, RayCrossingQuery query, out float nearT, out float farT)
{
  nearT                     = 0.0;
  farT                      = 0.0;
  const float lengthSquared = dot(d, d);
  if(!(lengthSquared > 0.0) || query.minT > query.maxT)
  {
    return 0;
  }
  const float directionLength = sqrt(lengthSquared);
  const vec3  unitDirection   = d * (1.0 / directionLength);
  const float radiusSquared   = radius * radius;
  const float ocSquared       = dot(p, p);
  const bool  inside          = ocSquared < radiusSquared;
  const float closest         = -dot(p, unitDirection);
  if(!inside && closest < query.minimumExteriorApproach)
  {
    return 0;
  }
  const float chordSquared = radiusSquared - ocSquared + closest * closest;
  if(chordSquared < query.minimumChordSquared)
  {
    return 0;
  }
  const float halfChord = sqrt(chordSquared);
  farT                  = (closest + halfChord) / directionLength;
  nearT                 = (closest - halfChord) / directionLength;
  const bool nearValid  = nearT >= query.minT && nearT <= query.maxT;
  const bool farValid   = farT >= query.minT && farT <= query.maxT;
  if(!nearValid && !farValid)
  {
    return 0;
  }
  if(!nearValid)
  {
    nearT = farT;
  }
  if(!farValid)
  {
    farT = nearT;
  }
  return nearT == farT ? 1 : 2;
}

// Sphere::surfaceNormalAtNonzeroPoint, local coordinates
vec3 sphereSurfaceNormalAtNonzeroPoint(vec3 point)
{
  return normalize(point);
}

// Sphere::queryFirstHit in local coordinates (the host validates the
// records, see VulkanParametricSceneRenderer): the first root in the query
// interval
int sphereQueryFirstHit(float radius, vec3 origin, vec3 direction, RayCrossingQuery query, out float t)
{
  float farT;
  if(sphereIntersectionRoots(origin, direction, radius, query, t, farT) == 0)
  {
    return RAY_FIRST_HIT_STATUS_MISS;
  }
  return RAY_FIRST_HIT_STATUS_HIT;
}

// First hit with every sphere of the buffer inside the world query: a hit
// shrinks query.maxT and replaces the hit record. Shadow rays (any hit) stop
// at the first one.
void spheresQueryFirstHit(vec3 origin, vec3 direction, inout RayCrossingQuery query, inout ParametricHit hit)
{
  int  closest = -1;
  vec3 closestNormal;
  for(int i = 0; i < pc.primitiveCounts.x; i++)
  {
    vec3  localOrigin;
    vec3  localDirection;
    float directionLength;
    if(!simpleBodyLocalRay(spheres[i].inverse, origin, direction, localOrigin, localDirection, directionLength))
    {
      continue;
    }
    float localT;
    if(sphereQueryFirstHit(spheres[i].radius, localOrigin, localDirection,
                           simpleBodyLocalQuery(query, directionLength), localT)
       != RAY_FIRST_HIT_STATUS_HIT)
    {
      continue;
    }
    query.maxT    = localT / directionLength;
    closest       = i;
    closestNormal = sphereSurfaceNormalAtNonzeroPoint(localOrigin + localT * localDirection);
    if(parametricIsAnyHit())
    {
      break;
    }
  }
  if(closest >= 0)
  {
    const Sphere s = spheres[closest];
    hit = parametricMakeHit(query.maxT, simpleBodyWorldNormal(s.inverse, closestNormal), s.material, s.hitGroup);
  }
}

#endif
