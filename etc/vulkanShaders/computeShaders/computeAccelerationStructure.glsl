// Traversal of VulkanComputeAccelerationStructure (vitral_vulkan14,
// package computeRayTracing): the compute shader counterpart of
// traceRayEXT over a two level acceleration structure, for devices without
// VK_KHR_ray_tracing_pipeline. Core GLSL 4.60 + std430 storage buffers only
// (no 64 bit types, no buffer references, no ray tracing extensions).
//
// The including shader defines, before #include:
//   CAS_SET                  descriptor set of the four buffers
//   CAS_BINDING_BLAS_NODES   VulkanBvhNode, bottom level (every mesh)
//   CAS_BINDING_TRIANGLES    VulkanComputeTriangle
//   CAS_BINDING_TLAS_NODES   VulkanBvhNode, top level
//   CAS_BINDING_INSTANCES    VulkanComputeInstance
// and optionally CAS_STACK_SIZE (default 32, enough for
// BinnedSahHierarchy::MAXIMUM_DEPTH = 30 of vitral, the builder).
//
// Traversal counters (VulkanComputeTraversalCounters, the GPU form of the
// acceleration structure counters of vitral RaytraceStatistics): define
//   CAS_BINDING_COUNTERS     VulkanComputeTraversalCounters (read write)
// and optionally CAS_COUNTERS_CONSTANT_ID (default 0), the specialization
// constant CAS_COUNTERS_ENABLED (false by default: the counting code is
// removed when the pipeline is created). The including shader calls
// casFlushCounters() once per invocation, after its last trace.
//
// The node buffers follow the flat binary tree contract of vitral
// (doc/flatBinaryTreeContract.md); empty boxes (lo > hi) always miss.
//
// Entry points:
//   bool casTraceClosest(origin, direction, tMin, tMax, cullMask, out hit)
//   bool casTraceAny(origin, direction, tMin, tMax, cullMask)
// Triangles are two sided (as VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_
// DISABLE_BIT_KHR) and opaque. The hit parameter t is measured along the
// world direction given, whatever the instance transform.
#ifndef COMPUTE_ACCELERATION_STRUCTURE_GLSL
#define COMPUTE_ACCELERATION_STRUCTURE_GLSL

#ifndef CAS_STACK_SIZE
#define CAS_STACK_SIZE 32
#endif

// inner node: count == 0, children leftOrFirst and leftOrFirst + 1
// leaf:       count  > 0, primitives leftOrFirst .. leftOrFirst + count - 1
struct CasNode
{
  vec3 lo;
  int  leftOrFirst;
  vec3 hi;
  int  count;
};

#ifdef CAS_BINDING_COUNTERS
#ifndef CAS_COUNTERS_CONSTANT_ID
#define CAS_COUNTERS_CONSTANT_ID 0
#endif
layout(constant_id = CAS_COUNTERS_CONSTANT_ID) const bool CAS_COUNTERS_ENABLED = false;
#else
const bool CAS_COUNTERS_ENABLED = false;
#endif

// Indices of VulkanComputeTraversalCounters::Counter
const int CAS_COUNTER_INSTANCE_TRAVERSALS   = 0;
const int CAS_COUNTER_INSTANCE_NODE_VISITS  = 1;
const int CAS_COUNTER_INSTANCE_ENTRY_TESTS  = 2;
const int CAS_COUNTER_PRIMITIVE_TRAVERSALS  = 3;
const int CAS_COUNTER_PRIMITIVE_NODE_VISITS = 4;
const int CAS_COUNTER_PRIMITIVE_TESTS       = 5;
const int CAS_COUNTER_COUNT                 = 6;

// Per invocation counts, added to the buffer once by casFlushCounters.
uint casCounts[CAS_COUNTER_COUNT] = uint[](0u, 0u, 0u, 0u, 0u, 0u);

void casCount(int counter, uint amount)
{
  if(CAS_COUNTERS_ENABLED)
  {
    casCounts[counter] += amount;
  }
}

struct CasTriangle
{
  vec3 v0;
  int  primitiveId;
  vec3 e1;
  int  reserved0;
  vec3 e2;
  int  reserved1;
};

struct CasInstance
{
  vec4  objectToWorld[3];  // rows of the 3x4 matrix
  vec4  worldToObject[3];
  ivec4 data;              // blasRoot, customIndex, sbtRecordOffset, mask
};

// What a closest hit shader receives through built-in variables
struct CasHit
{
  float t;                 // gl_HitTEXT
  vec2  barycentrics;      // hitAttributeEXT: weights of vertices 1 and 2
  int   primitiveId;       // gl_PrimitiveID
  int   instance;          // index of the CasInstance record
  int   customIndex;       // gl_InstanceCustomIndexEXT
  int   sbtRecordOffset;   // hit group of the instance
};

layout(set = CAS_SET, binding = CAS_BINDING_BLAS_NODES, std430) readonly buffer CasBlasNodes_
{
  CasNode casBlasNodes[];
};
layout(set = CAS_SET, binding = CAS_BINDING_TRIANGLES, std430) readonly buffer CasTriangles_
{
  CasTriangle casTriangles[];
};
layout(set = CAS_SET, binding = CAS_BINDING_TLAS_NODES, std430) readonly buffer CasTlasNodes_
{
  CasNode casTlasNodes[];
};
layout(set = CAS_SET, binding = CAS_BINDING_INSTANCES, std430) readonly buffer CasInstances_
{
  CasInstance casInstances[];
};
#ifdef CAS_BINDING_COUNTERS
// One (low, high) pair per counter
layout(set = CAS_SET, binding = CAS_BINDING_COUNTERS, std430) buffer CasCounters_
{
  uvec2 casCounters[];
};
#endif

// Adds the counts of this invocation to the counter buffer: 64 bit totals
// from 32 bit atomics, carrying into the high word when the low one wraps.
void casFlushCounters()
{
#ifdef CAS_BINDING_COUNTERS
  if(CAS_COUNTERS_ENABLED)
  {
    for(int i = 0; i < CAS_COUNTER_COUNT; i++)
    {
      const uint amount = casCounts[i];
      if(amount != 0u)
      {
        const uint before = atomicAdd(casCounters[i].x, amount);
        if(before + amount < before)
        {
          atomicAdd(casCounters[i].y, 1u);
        }
      }
      casCounts[i] = 0u;
    }
  }
#endif
}

vec3 casSafeInverse(vec3 d)
{
  const float tiny = 1e-20;
  return vec3(1.0) / vec3(abs(d.x) > tiny ? d.x : (d.x >= 0.0 ? tiny : -tiny),
                          abs(d.y) > tiny ? d.y : (d.y >= 0.0 ? tiny : -tiny),
                          abs(d.z) > tiny ? d.z : (d.z >= 0.0 ? tiny : -tiny));
}

// Slab test (Kay and Kajiya): entry parameter of the ray in the box clipped
// to [tMin, tMax], or a negative value on a miss. Empty boxes (lo > hi)
// always miss.
float casSlab(vec3 lo, vec3 hi, vec3 origin, vec3 invDir, float tMin, float tMax)
{
  if(any(greaterThan(lo, hi)))
  {
    return -1.0;
  }
  vec3  t0    = (lo - origin) * invDir;
  vec3  t1    = (hi - origin) * invDir;
  vec3  tn    = min(t0, t1);
  vec3  tf    = max(t0, t1);
  float tNear = max(max(tn.x, tn.y), max(tn.z, tMin));
  float tFar  = min(min(tf.x, tf.y), min(tf.z, tMax));
  return tNear <= tFar ? tNear : -1.0;
}

// Moller-Trumbore, two sided. Returns t in (tMin, tMax) or -1.
float casTriangle(CasTriangle tri, vec3 origin, vec3 dir, float tMin, float tMax, out vec2 uv)
{
  uv         = vec2(0.0);
  vec3  p    = cross(dir, tri.e2);
  float det  = dot(tri.e1, p);
  if(det == 0.0)
  {
    return -1.0;
  }
  float inv  = 1.0 / det;
  vec3  s    = origin - tri.v0;
  float u    = dot(s, p) * inv;
  if(u < 0.0 || u > 1.0)
  {
    return -1.0;
  }
  vec3  q    = cross(s, tri.e1);
  float v    = dot(dir, q) * inv;
  if(v < 0.0 || u + v > 1.0)
  {
    return -1.0;
  }
  float t    = dot(tri.e2, q) * inv;
  if(t <= tMin || t >= tMax)
  {
    return -1.0;
  }
  uv = vec2(u, v);
  return t;
}

// Bottom level traversal in object space. Shortens tMax on each hit; with
// anyHit it stops at the first one.
bool casTraverseBlas(int root, vec3 origin, vec3 dir, float tMin, inout float tMax, bool anyHit,
                     out vec2 uv, out int primitiveId)
{
  uv          = vec2(0.0);
  primitiveId = -1;
  vec3  invDir = casSafeInverse(dir);
  int   nodeStack[CAS_STACK_SIZE];
  float distStack[CAS_STACK_SIZE];
  int   sp   = 0;
  bool  hit  = false;
  casCount(CAS_COUNTER_PRIMITIVE_TRAVERSALS, 1u);

  float rootDist = casSlab(casBlasNodes[root].lo, casBlasNodes[root].hi, origin, invDir, tMin, tMax);
  if(rootDist < 0.0)
  {
    return false;
  }
  nodeStack[sp] = root;
  distStack[sp] = rootDist;
  sp++;

  while(sp > 0)
  {
    sp--;
    if(distStack[sp] > tMax)
    {
      continue;
    }
    CasNode node = casBlasNodes[nodeStack[sp]];
    casCount(CAS_COUNTER_PRIMITIVE_NODE_VISITS, 1u);
    if(node.count > 0)
    {
      for(int i = node.leftOrFirst; i < node.leftOrFirst + node.count; i++)
      {
        casCount(CAS_COUNTER_PRIMITIVE_TESTS, 1u);
        CasTriangle tri = casTriangles[i];
        vec2        triUv;
        float       t = casTriangle(tri, origin, dir, tMin, tMax, triUv);
        if(t > 0.0)
        {
          tMax        = t;
          uv          = triUv;
          primitiveId = tri.primitiveId;
          hit         = true;
          if(anyHit)
          {
            return true;
          }
        }
      }
      continue;
    }
    int   left  = node.leftOrFirst;
    int   right = left + 1;
    float dl    = casSlab(casBlasNodes[left].lo, casBlasNodes[left].hi, origin, invDir, tMin, tMax);
    float dr    = casSlab(casBlasNodes[right].lo, casBlasNodes[right].hi, origin, invDir, tMin, tMax);
    // Push the farther child first, so the nearer one is visited first.
    if(dl >= 0.0 && dr >= 0.0 && dl < dr)
    {
      int   ti = left;
      left     = right;
      right    = ti;
      float tf = dl;
      dl       = dr;
      dr       = tf;
    }
    if(dl >= 0.0 && sp < CAS_STACK_SIZE)
    {
      nodeStack[sp] = left;
      distStack[sp] = dl;
      sp++;
    }
    if(dr >= 0.0 && sp < CAS_STACK_SIZE)
    {
      nodeStack[sp] = right;
      distStack[sp] = dr;
      sp++;
    }
  }
  return hit;
}

vec3 casTransformPoint(vec4 rows[3], vec3 p)
{
  vec4 h = vec4(p, 1.0);
  return vec3(dot(rows[0], h), dot(rows[1], h), dot(rows[2], h));
}

vec3 casTransformVector(vec4 rows[3], vec3 v)
{
  return vec3(dot(rows[0].xyz, v), dot(rows[1].xyz, v), dot(rows[2].xyz, v));
}

// Normal from object to world space: transpose of the world to object 3x3
// (what `nrm * gl_WorldToObjectEXT` computes), not normalized.
vec3 casTransformNormal(int instance, vec3 n)
{
  CasInstance inst = casInstances[instance];
  return n.x * inst.worldToObject[0].xyz + n.y * inst.worldToObject[1].xyz
         + n.z * inst.worldToObject[2].xyz;
}

// gl_ObjectToWorldEXT * vec4(p, 1)
vec3 casObjectToWorldPoint(int instance, vec3 p)
{
  CasInstance inst = casInstances[instance];
  return casTransformPoint(inst.objectToWorld, p);
}

bool casTraverse(vec3 origin, vec3 dir, float tMin, float tMax, uint cullMask, bool anyHit, out CasHit hit)
{
  hit.t               = tMax;
  hit.barycentrics    = vec2(0.0);
  hit.primitiveId     = -1;
  hit.instance        = -1;
  hit.customIndex     = -1;
  hit.sbtRecordOffset = 0;

  vec3  invDir = casSafeInverse(dir);
  int   nodeStack[CAS_STACK_SIZE];
  int   sp    = 0;
  bool  found = false;
  float closest = tMax;
  casCount(CAS_COUNTER_INSTANCE_TRAVERSALS, 1u);

  nodeStack[sp++] = 0;
  while(sp > 0)
  {
    CasNode node = casTlasNodes[nodeStack[--sp]];
    if(casSlab(node.lo, node.hi, origin, invDir, tMin, closest) < 0.0)
    {
      continue;
    }
    casCount(CAS_COUNTER_INSTANCE_NODE_VISITS, 1u);
    if(node.count > 0)
    {
      for(int i = node.leftOrFirst; i < node.leftOrFirst + node.count; i++)
      {
        CasInstance inst = casInstances[i];
        if((uint(inst.data.w) & cullMask) == 0u)
        {
          continue;
        }
        casCount(CAS_COUNTER_INSTANCE_ENTRY_TESTS, 1u);
        vec3  objOrigin = casTransformPoint(inst.worldToObject, origin);
        vec3  objDir    = casTransformVector(inst.worldToObject, dir);
        vec2  uv;
        int   primitiveId;
        float t = closest;
        if(casTraverseBlas(inst.data.x, objOrigin, objDir, tMin, t, anyHit, uv, primitiveId))
        {
          closest             = t;
          found               = true;
          hit.t               = t;
          hit.barycentrics    = uv;
          hit.primitiveId     = primitiveId;
          hit.instance        = i;
          hit.customIndex     = inst.data.y;
          hit.sbtRecordOffset = inst.data.z;
          if(anyHit)
          {
            return true;
          }
        }
      }
      continue;
    }
    if(sp + 2 <= CAS_STACK_SIZE)
    {
      nodeStack[sp++] = node.leftOrFirst + 1;
      nodeStack[sp++] = node.leftOrFirst;
    }
  }
  return found;
}

bool casTraceClosest(vec3 origin, vec3 dir, float tMin, float tMax, uint cullMask, out CasHit hit)
{
  return casTraverse(origin, dir, tMin, tMax, cullMask, false, hit);
}

bool casTraceAny(vec3 origin, vec3 dir, float tMin, float tMax, uint cullMask)
{
  CasHit hit;
  return casTraverse(origin, dir, tMin, tMax, cullMask, true, hit);
}

#endif
