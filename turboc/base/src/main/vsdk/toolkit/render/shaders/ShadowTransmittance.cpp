#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/render/TraceWorkspace.h"
#include "vsdk/toolkit/render/shaders/ShadowTransmittance.h"

double ShadowTransmittance::evaluate(
    const Ray& shadowRay,
    double maxShadowDistance,
    const PreparedSimpleScene& scene,
    TraceWorkspace* workspace,
    BOOLEAN recordStatistics)
{
    if ( workspace == 0 ) return 1.0;

    workspace->getRayStatistics().recordShadowRay();
    return scene.transmittance(shadowRay, VSDK::EPSILON, maxShadowDistance,
        workspace->shadowCandidateHit(), workspace->getRayQuery(), recordStatistics);
}
