#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/scene/SceneIntersector.h"
#include "vsdk/toolkit/render/TraceWorkspace.h"
#include "vsdk/toolkit/render/shaders/ShadowTransmittance.h"

double ShadowTransmittance::evaluate(
    const Ray& shadowRay,
    double maxShadowDistance,
    const SceneIntersector& scene,
    TraceWorkspace* workspaceRef,
    bool recordStatistics)
{
    if ( workspaceRef == 0 || !workspaceRef->areShadowsEnabled() ) return 1.0;

    workspaceRef->getRayStatistics().recordShadowRay();
    return scene.transmittance(shadowRay, VSDK::EPSILON, maxShadowDistance,
        workspaceRef->shadowCandidateHit(), &workspaceRef->getRayQuery(), recordStatistics);
}
