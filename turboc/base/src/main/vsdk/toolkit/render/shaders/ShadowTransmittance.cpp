#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/render/TraceWorkspace.h"
#include "vsdk/toolkit/render/shaders/ShadowTransmittance.h"

double ShadowTransmittance::evaluate(
    const Ray& shadowRay,
    double maxShadowDistance,
    const PreparedSimpleScene& scene,
    TraceWorkspace* workspaceRef,
    BOOLEAN recordStatistics)
{
    if ( workspaceRef == 0 ) return 1.0;

    workspaceRef->getRayStatistics().recordShadowRay();
    return scene.transmittance(shadowRay, VSDK::EPSILON, maxShadowDistance,
        workspaceRef->shadowCandidateHit(), workspaceRef->getRayQuery(), recordStatistics);
}
