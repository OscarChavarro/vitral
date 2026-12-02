#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/render/TraceWorkspace.h"
TraceWorkspace::TraceWorkspace()
    : traversalCandidateHit(RayHit::DETAIL_NONE, FALSE),
      nearestHit(RayHit::DETAIL_NONE, FALSE),
      shadowCandidateHitObj(RayHit::DETAIL_NONE, FALSE),
      rayQuery(new RayQueryWorkspace())
{
    initialize(DEFAULT_MAX_RECURSION_LEVEL);
}

TraceWorkspace::TraceWorkspace(int maxRecursionLevel)
    : traversalCandidateHit(RayHit::DETAIL_NONE, FALSE),
      nearestHit(RayHit::DETAIL_NONE, FALSE),
      shadowCandidateHitObj(RayHit::DETAIL_NONE, FALSE),
      rayQuery(new RayQueryWorkspace())
{
    initialize(maxRecursionLevel);
}

TraceWorkspace::TraceWorkspace(const TraceWorkspace& other)
    : traversalCandidateHit(other.traversalCandidateHit),
      nearestHit(other.nearestHit),
      shadowCandidateHitObj(other.shadowCandidateHitObj),
      reflectionHits(other.reflectionHits),
      shadingHits(other.shadingHits),
      reflectionColors(other.reflectionColors),
      mediumIndices(other.mediumIndices),
      rayQuery(new RayQueryWorkspace()),
      rayStatistics(other.rayStatistics)
{
}

TraceWorkspace& TraceWorkspace::operator=(const TraceWorkspace& other)
{
    if ( this != &other ) {
        traversalCandidateHit = other.traversalCandidateHit;
        nearestHit = other.nearestHit;
        shadowCandidateHitObj = other.shadowCandidateHitObj;
        reflectionHits = other.reflectionHits;
        shadingHits = other.shadingHits;
        reflectionColors = other.reflectionColors;
        mediumIndices = other.mediumIndices;
        rayStatistics = other.rayStatistics;
        // The scratch is kept: it holds nothing worth copying
    }
    return *this;
}

TraceWorkspace::~TraceWorkspace()
{
    delete rayQuery;
}

void TraceWorkspace::initialize(int maxRecursionLevel)
{
    int levels = maxRecursionLevel + 1;
    reflectionHits.ensureCapacity((long int)levels);
    shadingHits.ensureCapacity((long int)levels);
    reflectionColors.ensureCapacity((long int)levels);
    mediumIndices.ensureCapacity((long int)levels);
    for ( int i = 0; i < levels; i++ ) {
        reflectionHits.add(RayHit(RayHit::DETAIL_NONE, FALSE));
        shadingHits.add(RayHit());
        reflectionColors.add(ColorRgb());
    }
}

RayHit* TraceWorkspace::shadowCandidateHit()
{
    return &shadowCandidateHitObj;
}

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98
