// Parametric mode: a wavefront Whitted ray tracer made only of compute
// shaders, with explicit ray-surface intersections instead of triangle
// meshes and a BVH. Every frame, after parametricRayGeneration.comp has
// written the camera rays, for each bounce:
//
//   1. parametricIntersect.comp over the active rays (closest hit)
//   2. parametricShade.comp: local shading assuming the light occluded,
//      shadow ray per lit hit, next (refracted) ray, output
//   3. parametricIntersect.comp over the shadow rays (any hit)
//   4. parametricShadowResolve.comp: the light of the unoccluded points
//
// Work queues keep the dispatches proportional to the live rays: a queue
// is a list of pixel indices with its count, filled with atomics by the
// stage that produces the rays (ray generation and shading) and consumed by
// the next stages through vkCmdDispatchIndirect, whose arguments
// parametricQueueDispatch.comp writes from the count. The active path
// queues and the shadow queues come in pairs that alternate between
// bounces, so a queue is emptied while the other one of its pair is used.
//
// Each primitive type owns its module (sphere.glsl, infinitePlane.glsl) and
// its storage buffer, and fills the hit record (parametricMakeHit) with the
// distance, normal and material: no later stage needs to know the primitive
// types. parametricIntersect.comp links the modules into one dispatch.
//
// The modules are GLSL counterparts of the vitral classes the scene is made
// of (vsdk/toolkit/environment/geometry/volume/Sphere,
// .../surface/InfinitePlane, .../element/RayCrossingQuery,
// .../scene/SimpleBody with an AffinePlacement): same names, same local
// coordinates and parameters, same algorithms, in float instead of double.
// Keep them in step with their C++ counterparts.
//
// Keep the shading in step with raytraceCompute.comp: the parametric and
// mesh modes must give close images.
#ifndef PARAMETRIC_COMMON_GLSL
#define PARAMETRIC_COMMON_GLSL

#include "sceneTypes.glsl"

// Bindings of the push descriptor set, see render/common/ParametricBindings.h
#define PARAMETRIC_BINDING_IMAGE 0
#define PARAMETRIC_BINDING_RAYS 1
#define PARAMETRIC_BINDING_HITS 2
#define PARAMETRIC_BINDING_PATHS 3
#define PARAMETRIC_BINDING_MATERIALS 4
#define PARAMETRIC_BINDING_SPHERES 5
#define PARAMETRIC_BINDING_INFINITE_PLANES 6
#define PARAMETRIC_BINDING_QUEUES 7
#define PARAMETRIC_BINDING_QUEUE_COUNTERS 8
#define PARAMETRIC_BINDING_PENDING_LIGHT 9

// VulkanParametricRaytracingRenderer::WORKGROUP_SIZE
#define PARAMETRIC_WORKGROUP_SIZE 64

// ParametricHit::materialHitGroup when nothing was hit
const uint PARAMETRIC_NO_HIT = 0xFFFFFFFFu;

// Queues (VulkanParametricRaytracingRenderer::Queue): active paths 0 and 1,
// shadow rays 2 and 3
const int PARAMETRIC_QUEUE_COUNT = 4;

// The records are packed scalars (std430 aligns them to 4 bytes), as small
// as possible: every stage streams them through memory.
//
// The image is traced in tiles, one after another, so the records of a tile
// stay in the cache through all the stages; "pixel" is a pixel of the tile,
// row major (parametricTexel). Rays 0 .. pixels - 1 are the primary rays of
// each pixel, rays pixels .. 2 pixels - 1 their shadow rays; the same for
// the hits. Only the
// rays in a queue are traced. A primary ray has a unit direction and is
// traced for t in (PARAMETRIC_T_MIN, PARAMETRIC_T_MAX); a shadow ray goes to
// the light, direction = light distance * L, for t in
// (PARAMETRIC_T_MIN / light distance, 1). 24 bytes.
struct ParametricRay
{
  float ox, oy, oz;
  float dx, dy, dz;
};

// Closest hit: t, world normal (octahedral, two 16 bit snorm), material
// index (low 24 bits) and hit group (high 8 bits, 1: glass, as
// sbtRecordOffset), or PARAMETRIC_NO_HIT. 12 bytes.
struct ParametricHit
{
  float t;
  uint  normal;
  uint  materialHitGroup;
};

// Attenuation of the Whitted ray of one pixel (hitPayload of
// raycommon.glsl); the radiance gathered so far is in the image. 12 bytes.
struct ParametricColor
{
  float r, g, b;
};

struct PushConstantParametric
{
  PushConstantRay ray;
  // first ray of the queue entries (0 primary, pixels shadow), queue read,
  // any hit, bounce (parametricShade); parametricQueueDispatch: unused,
  // unused, queues to empty, queues to size (bit masks)
  ivec4 dispatchInfo;
  // pixels, active queue appended to by the shading,
  // maxComputeWorkGroupCount[0], shadow queue appended to by the shading
  ivec4 frameInfo;
  // spheres, infinite planes: one component per primitive type
  ivec4 primitiveCounts;
  // tile: image x and y of its first pixel, width, unused
  ivec4 tileInfo;
};

// clang-format off
layout(set = 0, binding = PARAMETRIC_BINDING_RAYS, std430) buffer ParametricRays_ { ParametricRay rays[]; };
layout(set = 0, binding = PARAMETRIC_BINDING_HITS, std430) buffer ParametricHits_ { ParametricHit hits[]; };
// PARAMETRIC_QUEUE_COUNT lists of `pixels` pixel indices, one after another
layout(set = 0, binding = PARAMETRIC_BINDING_QUEUES, std430) buffer ParametricQueues_ { uint queues[]; };
// Entry count and vkCmdDispatchIndirect arguments (x, y, z, unused) of each queue
layout(set = 0, binding = PARAMETRIC_BINDING_QUEUE_COUNTERS, std430) buffer ParametricQueueCounters_
{
  uint  queueCounts[PARAMETRIC_QUEUE_COUNT];
  uvec4 queueDispatch[PARAMETRIC_QUEUE_COUNT];
};
layout(push_constant) uniform _PushConstantParametric { PushConstantParametric pc; };
// clang-format on

const float PARAMETRIC_T_MIN = 0.001;
const float PARAMETRIC_T_MAX = 10000.0;

// Linear index of this invocation. Long dispatches come in rows of
// workgroups (maxComputeWorkGroupCount[0] can be as low as 65535).
uint parametricInvocationIndex()
{
  return gl_GlobalInvocationID.y * gl_NumWorkGroups.x * PARAMETRIC_WORKGROUP_SIZE + gl_GlobalInvocationID.x;
}

// Pixels of the tile
uint parametricPixelCount()
{
  return uint(pc.frameInfo.x);
}

// Image texel of a pixel of the tile
ivec2 parametricTexel(uint pixel)
{
  return pc.tileInfo.xy + ivec2(int(pixel) % pc.tileInfo.z, int(pixel) / pc.tileInfo.z);
}

// Pixel of the entry of this invocation in the queue read by the dispatch;
// false past the end of the queue
bool parametricQueueEntry(out uint pixel)
{
  const uint entry = parametricInvocationIndex();
  const int  queue = pc.dispatchInfo.y;
  pixel            = 0u;
  if(entry >= queueCounts[queue])
  {
    return false;
  }
  pixel = queues[uint(queue) * parametricPixelCount() + entry];
  return true;
}

void parametricQueueAppend(int queue, uint pixel)
{
  const uint entry                                     = atomicAdd(queueCounts[queue], 1u);
  queues[uint(queue) * parametricPixelCount() + entry] = pixel;
}

ParametricRay parametricMakeRay(vec3 origin, vec3 direction)
{
  return ParametricRay(origin.x, origin.y, origin.z, direction.x, direction.y, direction.z);
}

vec3 parametricRayOrigin(ParametricRay r)
{
  return vec3(r.ox, r.oy, r.oz);
}

vec3 parametricRayDirection(ParametricRay r)
{
  return vec3(r.dx, r.dy, r.dz);
}

ParametricColor parametricMakeColor(vec3 c)
{
  return ParametricColor(c.x, c.y, c.z);
}

vec3 parametricColor(ParametricColor c)
{
  return vec3(c.r, c.g, c.b);
}

// Octahedral normal encoding (Cigolle et al., JCGT 2014)
uint parametricPackNormal(vec3 n)
{
  n /= abs(n.x) + abs(n.y) + abs(n.z);
  vec2 e = n.xy;
  if(n.z < 0.0)
  {
    e = (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
  }
  return packSnorm2x16(e);
}

vec3 parametricUnpackNormal(uint packed)
{
  const vec2  e = unpackSnorm2x16(packed);
  vec3        n = vec3(e, 1.0 - abs(e.x) - abs(e.y));
  const float t = max(-n.z, 0.0);
  n.x += n.x >= 0.0 ? -t : t;
  n.y += n.y >= 0.0 ? -t : t;
  return normalize(n);
}

ParametricHit parametricNoHit()
{
  return ParametricHit(0.0, 0u, PARAMETRIC_NO_HIT);
}

bool parametricHitFound(ParametricHit h)
{
  return h.materialHitGroup != PARAMETRIC_NO_HIT;
}

int parametricHitMaterial(ParametricHit h)
{
  return int(h.materialHitGroup & 0xFFFFFFu);
}

int parametricHitGroup(ParametricHit h)
{
  return int(h.materialHitGroup >> 24);
}

//===========================================================================
// vitral environment/geometry/element

// RayFirstHitStatus (enum class, same order)
const int RAY_FIRST_HIT_STATUS_UNSUPPORTED   = 0;
const int RAY_FIRST_HIT_STATUS_HIT           = 1;
const int RAY_FIRST_HIT_STATUS_MISS          = 2;
const int RAY_FIRST_HIT_STATUS_INVALID_INPUT = 3;
const int RAY_FIRST_HIT_STATUS_INDETERMINATE = 4;

// RayCrossingQuery: interval in the original affine ray parameterization,
// including its endpoints, and the compatibility cutoffs
struct RayCrossingQuery
{
  float minT;
  float maxT;
  float minimumChordSquared;
  // Compatibility cutoff in normalized-direction distance units
  float minimumExteriorApproach;
};

// RayCrossingQuery(minT, maxT): no cutoffs
RayCrossingQuery rayCrossingQuery(float minT, float maxT)
{
  return RayCrossingQuery(minT, maxT, 0.0, uintBitsToFloat(0xFF800000u));
}

// VSDK::EPSILON
const float VSDK_EPSILON = 1e-6;

//===========================================================================
// Primitive modules

// Shadow rays: the first hit ends the search, no shading data needed
bool parametricIsAnyHit()
{
  return pc.dispatchInfo.z != 0;
}

ParametricHit parametricMakeHit(float t, vec3 worldNormal, int material, int hitGroup)
{
  return ParametricHit(t, parametricPackNormal(worldNormal), (uint(hitGroup) << 24) | (uint(material) & 0xFFFFFFu));
}

//===========================================================================
// Shading stages

void parametricLightAt(vec3 worldPos, out vec3 L, out float lightIntensity, out float lightDistance)
{
  lightIntensity = pc.ray.lightIntensity;
  lightDistance  = 100000.0;
  if(pc.ray.lightType == 0)
  {
    vec3 lDir      = pc.ray.lightPosition - worldPos;
    lightDistance  = length(lDir);
    lightIntensity = pc.ray.lightIntensity / (lightDistance * lightDistance);
    L              = normalize(lDir);
  }
  else
  {
    L = normalize(pc.ray.lightPosition);
  }
}

#endif
