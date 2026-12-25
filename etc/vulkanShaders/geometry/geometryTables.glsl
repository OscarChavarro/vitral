#ifndef GEOMETRY_TABLES_GLSL
#define GEOMETRY_TABLES_GLSL

#include "common/real.glsl"
#include "geometry/geometryTypes.glsl"

// The contract of the geometry modules.
//
// The scene is five tables of plain numbers, written by the packers of
// `vsdk/toolkit/render/vulkan14/preparedScene`:
//   numbers[]          the `real` data of every geometry
//   integers[]         the integer data of every geometry
//   geometryRecords[]  type of a geometry and where its data begins
//   bodyRecords[]      placed geometries
//   hierarchyNodes[]   flat binary trees (doc/flatBinaryTreeContract.md)
//
// A module `xxx.glsl` of the class `Xxx` offers, in the local coordinates of
// the geometry and with a unit direction:
//
//   bool xxxIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin,
//       real tMax, inout GeometryHit hit)
//       nearest hit with tMin < t < tMax; `hit` changes only when it is true
//   bool xxxIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin,
//       real tMax)
//   bool xxxCollectCrossings(GeometryRecord g, rvec3 o, rvec3 d, real tMin)
//       solids: calls addCrossing for each boundary with t >= tMin, in
//       increasing t; returns whether the ray is inside at tMin
//   int xxxClassify(GeometryRecord g, rvec3 p)
//       solids: CLASSIFY_INSIDE, CLASSIFY_BOUNDARY or CLASSIFY_OUTSIDE
//   void xxxSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d,
//       GeometryHit hit, inout SurfaceDetail detail)
//       normal, tangent and texture coordinates of a hit. The data of a
//       solid depend only on `hit.t` and `hit.element`: a CSG hit does not
//       have u and v.
//
// Modules do not know materials, placements nor integrators, and take the
// interval of t from the caller: no tolerance against self intersections is
// written here.

#ifndef GEOMETRY_SET
#define GEOMETRY_SET 0
#endif

struct GeometryRecord {
    int type;
    int number;  // First value of the geometry in numbers[]
    int integer; // First value of the geometry in integers[]
    int node;    // Root of its hierarchy in hierarchyNodes[], or -1
};

struct HierarchyNode {
    vec3 minimum;
    int leftOrFirst;
    vec3 maximum;
    int count;
};

// A placed geometry: a body of the scene, or a leaf of a CSG body
struct BodyRecord {
    int geometry;  // Index in geometryRecords[]
    int csg;       // First value of its CSG expression in integers[], or -1
    int placement; // First value of its 24 in numbers[]: rows of the inverse
                   // map (world to local), then of the forward one
    int appearance; // Its first material index: opaque here
};

layout(std430, set = GEOMETRY_SET, binding = 0) readonly buffer NumberTable {
    real numbers[];
};
layout(std430, set = GEOMETRY_SET, binding = 1) readonly buffer IntegerTable {
    int integers[];
};
layout(std430, set = GEOMETRY_SET, binding = 2) readonly buffer GeometryRecordTable {
    GeometryRecord geometryRecords[];
};
layout(std430, set = GEOMETRY_SET, binding = 3) readonly buffer HierarchyNodeTable {
    HierarchyNode hierarchyNodes[];
};
layout(std430, set = GEOMETRY_SET, binding = 4) readonly buffer BodyRecordTable {
    BodyRecord bodyRecords[];
};

// Bit of each type of geometry that the scene has: a pipeline is built
// without the code of the other ones
layout(constant_id = 0) const uint GEOMETRY_TYPES = 0xFFFFFFFFu;

bool hasGeometryType(int type)
{
    return (GEOMETRY_TYPES & (1u << type)) != 0u;
}

struct GeometryHit {
    real t;
    real u; // Parameters inside the element, of the module's own meaning
    real v;
    int element; // Face, triangle, patch... of the geometry
};

struct SurfaceDetail {
    rvec3 point;
    rvec3 objectPoint; // Before the placement of the body
    rvec3 normal;
    rvec3 tangent;
    real u;
    real v;
    int appearance; // Material index
    real placementReach; // Largest coordinate of the origin of the geometry
};

const int CLASSIFY_INSIDE = 0;
const int CLASSIFY_BOUNDARY = 1;
const int CLASSIFY_OUTSIDE = 2;

int classifySign(real value)
{
    return value < real(0) ? CLASSIFY_INSIDE :
        value > real(0) ? CLASSIFY_OUTSIDE : CLASSIFY_BOUNDARY;
}

rvec3 readNumbers3(int i)
{
    return rvec3(numbers[i], numbers[i + 1], numbers[i + 2]);
}

rvec4 readNumbers4(int i)
{
    return rvec4(numbers[i], numbers[i + 1], numbers[i + 2], numbers[i + 3]);
}

// Boundary crossings ---------------------------------------------------------
//
// One list per invocation. A solid adds its crossings after the ones that
// are already there; a CSG body has those of all its leaves.

const int MAXIMUM_CROSSINGS = 64;

int crossingCount;
bool crossingOverflow;
real crossingT[MAXIMUM_CROSSINGS];
int crossingElement[MAXIMUM_CROSSINGS];
bool crossingEntering[MAXIMUM_CROSSINGS]; // Whether the ray is inside past it

void clearCrossings()
{
    crossingCount = 0;
    crossingOverflow = false;
}

void addCrossing(real t, int element, bool entering)
{
    if ( crossingCount >= MAXIMUM_CROSSINGS ) {
        crossingOverflow = true;
        return;
    }
    crossingT[crossingCount] = t;
    crossingElement[crossingCount] = element;
    crossingEntering[crossingCount] = entering;
    crossingCount++;
}

// Hierarchies ----------------------------------------------------------------

const int HIERARCHY_STACK_SIZE = 32;

rvec3 inverseDirection(rvec3 d)
{
    // A tiny component instead of zero keeps the slab products finite
    const real tiny = real(1.0) / REAL_MAX * real(1024.0);
    rvec3 safe = rvec3(
        abs(d.x) < tiny ? (d.x < real(0) ? -tiny : tiny) : d.x,
        abs(d.y) < tiny ? (d.y < real(0) ? -tiny : tiny) : d.y,
        abs(d.z) < tiny ? (d.z < real(0) ? -tiny : tiny) : d.z);
    return real(1.0) / safe;
}

// Entry distance of the box of a node, or REAL_MAX when the ray misses it.
// The far side grows by the rounding of the slab products, so that a hit on
// the box itself is never lost.
real enterNode(int node, rvec3 o, rvec3 inverse, real tMin, real tMax)
{
    rvec3 a = (rvec3(hierarchyNodes[node].minimum) - o) * inverse;
    rvec3 b = (rvec3(hierarchyNodes[node].maximum) - o) * inverse;
    rvec3 low = min(a, b);
    rvec3 high = max(a, b);
    real entry = max(max(low.x, low.y), max(low.z, tMin));
    real exit = min(min(high.x, high.y), high.z);
    exit += abs(exit) * (real(8.0) * REAL_EPSILON);
    entry -= abs(entry) * (real(8.0) * REAL_EPSILON);
    return entry <= exit && entry <= tMax ? entry : REAL_MAX;
}

#endif
