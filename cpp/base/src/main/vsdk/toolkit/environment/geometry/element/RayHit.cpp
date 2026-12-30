#include "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
static const Vector3Dd ZERO_VECTOR;

RayHit::RayHit() : RayHit(DETAIL_ALL, true) {}

RayHit::RayHit(int requiredDetailMask) : RayHit(requiredDetailMask, true) {}

RayHit::RayHit(int requiredDetailMask, bool storeRay)
    : point(ZERO_VECTOR), normal(ZERO_VECTOR), tangent(ZERO_VECTOR),
      u(0), v(0),
      objectPoint(ZERO_VECTOR),
      ray(),
      hasRay(false),
      requiredDetailMask(requiredDetailMask),
      storeRay(storeRay),
      hitDistance(0),
      hitDistanceKnown(false),
      meshIndex(-1),
      triangleIndex(-1),
      instanceIndex(-1),
      materialIndex(-1)
{
    clear();
    RaytraceStatistics::recordRayHitInstance();
}

RayHit::RayHit(const RayHit& other)
    : point(ZERO_VECTOR), normal(ZERO_VECTOR), tangent(ZERO_VECTOR),
      u(0), v(0),
      objectPoint(ZERO_VECTOR),
      ray(),
      hasRay(false),
      requiredDetailMask(other.requiredDetailMask),
      storeRay(other.storeRay),
      hitDistance(0),
      hitDistanceKnown(false),
      meshIndex(-1),
      triangleIndex(-1),
      instanceIndex(-1),
      materialIndex(-1)
{
    clone(other);
}

RayHit::~RayHit()
{
}

void RayHit::clear()
{
    point = ZERO_VECTOR;
    normal = ZERO_VECTOR;
    tangent = ZERO_VECTOR;
    u = 0;
    v = 0;
    objectPoint = ZERO_VECTOR;
    hasRay = false;
    availableDetailMask = DETAIL_NONE;
    detailAvailabilityKnown = false;
    hitDistance = 0;
    hitDistanceKnown = false;
    meshIndex = -1;
    triangleIndex = -1;
    instanceIndex = -1;
    materialIndex = -1;
}

void RayHit::reset(int newRequiredDetailMask)
{
    requiredDetailMask = newRequiredDetailMask;
    clear();
}

void RayHit::clone(const RayHit& other)
{
    RaytraceStatistics::recordHitInfoClone();
    requiredDetailMask = other.requiredDetailMask;
    storeRay = other.storeRay;
    availableDetailMask = other.availableDetailMask;
    detailAvailabilityKnown = other.detailAvailabilityKnown;
    hitDistance = other.hitDistance;
    hitDistanceKnown = other.hitDistanceKnown;
    meshIndex = other.meshIndex;
    triangleIndex = other.triangleIndex;
    instanceIndex = other.instanceIndex;
    materialIndex = other.materialIndex;
    point = other.point;
    normal = other.normal;
    tangent = other.tangent;
    u = other.u;
    v = other.v;
    objectPoint = other.objectPoint;

    hasRay = other.hasRay;
    if ( hasRay ) {
        ray = other.ray;
    }
}

bool RayHit::isFrontFacing() const
{
    return hasRay && ray.getDirection().dotProduct(normal) < 0;
}
