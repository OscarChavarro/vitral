#ifndef __TRACE_WORKSPACE__
#define __TRACE_WORKSPACE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
class RayQueryWorkspace;
class TraceWorkspace {
public:
    enum { DEFAULT_MAX_RECURSION_LEVEL = 8 };

private:
    RayHit traversalCandidateHit;
    RayHit nearestHit;
    RayHit shadowCandidateHitObj;
    ArrayList<RayHit> reflectionHits;
    ArrayList<RayHit> shadingHits;
    ArrayList<ColorRgb> reflectionColors;
    /** Indices of refraction of the transmissive solids that contain the
    current ray, innermost last; empty means the ray travels in vacuum. */
    ArrayList<double> mediumIndices;
    /** Scratch of the ray queries (traversal stacks).
    C++ port note: in the heap, not a member as in the cpp port, to keep
    the traversal stacks off the stack (32 KB in the DOS programs); a copy
    of the workspace gets new scratch */
    /// OWN: deleted in `TraceWorkspace::~TraceWorkspace`.
    RayQueryWorkspace* rayQuery;
    /** Rays traced with this workspace, by purpose (always counted) */
    RenderRayStatistics rayStatistics;

public:
    TraceWorkspace();
    explicit TraceWorkspace(int maxRecursionLevel);
    TraceWorkspace(const TraceWorkspace& other);
    TraceWorkspace& operator=(const TraceWorkspace& other);
    ~TraceWorkspace();

    /// BORROW (return): address of `shadowCandidateHitObj`; never deleted by the caller.
    RayHit* shadowCandidateHit();

private:
    void initialize(int maxRecursionLevel);

public:
    const RayHit &getTraversalCandidateHit() const { return traversalCandidateHit; }
    RayHit &getTraversalCandidateHit() { return traversalCandidateHit; }
    const RayHit &getNearestHit() const { return nearestHit; }
    RayHit &getNearestHit() { return nearestHit; }
    const RayHit &getShadowCandidateHitObj() const { return shadowCandidateHitObj; }
    const ArrayList<RayHit> &getReflectionHits() const { return reflectionHits; }
    ArrayList<RayHit> &getReflectionHits() { return reflectionHits; }
    const ArrayList<RayHit> &getShadingHits() const { return shadingHits; }
    ArrayList<RayHit> &getShadingHits() { return shadingHits; }
    const ArrayList<ColorRgb> &getReflectionColors() const { return reflectionColors; }
    const ArrayList<double> &getMediumIndices() const { return mediumIndices; }
    ArrayList<double> &getMediumIndices() { return mediumIndices; }
    /// BORROW (return): attribute `rayQuery`; never deleted by the caller.
    RayQueryWorkspace *getRayQuery() const { return rayQuery; }
    const RenderRayStatistics &getRayStatistics() const { return rayStatistics; }
    RenderRayStatistics &getRayStatistics() { return rayStatistics; }
};

#endif
