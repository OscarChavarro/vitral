// Parametric mode: placement of a geometry in the world, the GLSL
// counterpart of vitral SimpleBody with an AffinePlacement
// (vsdk/toolkit/environment/scene): the geometry is defined in its own local
// coordinates, and SimpleBody::doIntersectionWithAffinePlacement takes the
// ray there with the inverse of the placement, intersects it with a unit
// direction, and brings the distance and the normal back (the normal with the
// transpose of the inverse). Only the inverse is stored: the first three rows
// of AffinePlacement::getInverse, a column-vector matrix.
#ifndef PARAMETRIC_SIMPLE_BODY_GLSL
#define PARAMETRIC_SIMPLE_BODY_GLSL

#include "parametricCommon.glsl"

// Local ray of a world ray; directionLength converts local distances into
// world ones (worldT = localT / directionLength). False for a degenerate
// placement, as SimpleBody (no hit).
bool simpleBodyLocalRay(vec4 inverse[3], vec3 origin, vec3 direction, out vec3 localOrigin, out vec3 localDirection,
                        out float directionLength)
{
  const vec4 o    = vec4(origin, 1.0);
  localOrigin     = vec3(dot(inverse[0], o), dot(inverse[1], o), dot(inverse[2], o));
  const vec3 raw  = vec3(dot(inverse[0].xyz, direction), dot(inverse[1].xyz, direction), dot(inverse[2].xyz, direction));
  directionLength = length(raw);
  if(!(directionLength > VSDK_EPSILON))
  {
    localDirection = vec3(0.0);
    return false;
  }
  localDirection = raw * (1.0 / directionLength);
  return true;
}

// Local query of a world query: same interval in local distances
RayCrossingQuery simpleBodyLocalQuery(RayCrossingQuery query, float directionLength)
{
  query.minT *= directionLength;
  query.maxT *= directionLength;
  return query;
}

// World normal of a local normal: transpose of the inverse, normalized
vec3 simpleBodyWorldNormal(vec4 inverse[3], vec3 n)
{
  return normalize(n.x * inverse[0].xyz + n.y * inverse[1].xyz + n.z * inverse[2].xyz);
}

#endif
