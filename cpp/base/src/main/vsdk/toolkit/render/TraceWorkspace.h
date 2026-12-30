#ifndef __TRACE_WORKSPACE__
#define __TRACE_WORKSPACE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
class TraceWorkspace {
public:
    static const int DEFAULT_MAX_RECURSION_LEVEL = 8;

private:
    RayHit traversalCandidateHit;
    RayHit nearestHit;
    RayHit shadowCandidateHitObj;
    java::ArrayList<RayHit> reflectionHits;
    java::ArrayList<RayHit> shadingHits;
    java::ArrayList<ColorRgb> reflectionColors;
    /** Indices of refraction of the transmissive solids that contain the
    current ray, innermost last; empty means the ray travels in vacuum. */
    java::ArrayList<double> mediumIndices;
    /** Scratch of the ray queries (traversal stacks) */
    RayQueryWorkspace rayQuery;
    /** Rays traced with this workspace, by purpose (always counted) */
    RenderRayStatistics rayStatistics;
    /** False: the lights reach every point, and no shadow ray is traced */
    bool shadowsEnabled;

public:

    TraceWorkspace();
    explicit TraceWorkspace(int maxRecursionLevel);

    /// BORROW (return): address of `shadowCandidateHitObj`; never deleted by the caller.
    RayHit* shadowCandidateHit();

    const RayHit &getTraversalCandidateHit() const { return traversalCandidateHit; }
    RayHit &getTraversalCandidateHit() { return traversalCandidateHit; }
    const RayHit &getNearestHit() const { return nearestHit; }
    RayHit &getNearestHit() { return nearestHit; }
    const RayHit &getShadowCandidateHitObj() const { return shadowCandidateHitObj; }
    const java::ArrayList<RayHit> &getReflectionHits() const { return reflectionHits; }
    java::ArrayList<RayHit> &getReflectionHits() { return reflectionHits; }
    const java::ArrayList<RayHit> &getShadingHits() const { return shadingHits; }
    java::ArrayList<RayHit> &getShadingHits() { return shadingHits; }
    const java::ArrayList<ColorRgb> &getReflectionColors() const { return reflectionColors; }
    const java::ArrayList<double> &getMediumIndices() const { return mediumIndices; }
    java::ArrayList<double> &getMediumIndices() { return mediumIndices; }
    const RayQueryWorkspace &getRayQuery() const { return rayQuery; }
    RayQueryWorkspace &getRayQuery() { return rayQuery; }
    const RenderRayStatistics &getRayStatistics() const { return rayStatistics; }
    RenderRayStatistics &getRayStatistics() { return rayStatistics; }
    bool areShadowsEnabled() const { return shadowsEnabled; }
    void setShadowsEnabled(bool enabled) { shadowsEnabled = enabled; }
};

#endif
