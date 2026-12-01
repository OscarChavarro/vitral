#ifndef __TRACE_WORKSPACE__
#define __TRACE_WORKSPACE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
class RayQueryWorkspace;
class TraceWorkspace {
public:
    enum { DEFAULT_MAX_RECURSION_LEVEL = 8 };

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
    RayQueryWorkspace* rayQuery;
    /** Rays traced with this workspace, by purpose (always counted) */
    RenderRayStatistics rayStatistics;

    TraceWorkspace();
    explicit TraceWorkspace(int maxRecursionLevel);
    TraceWorkspace(const TraceWorkspace& other);
    TraceWorkspace& operator=(const TraceWorkspace& other);
    ~TraceWorkspace();

    RayHit* shadowCandidateHit();

private:
    void initialize(int maxRecursionLevel);
};

#endif
