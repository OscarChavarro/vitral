#include "vsdk/toolkit/environment/scene/PreparedSceneIntersector.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"

PreparedSceneIntersector::PreparedSceneIntersector(const PreparedSimpleScene& scene) : scene(scene)
{
}

bool PreparedSceneIntersector::closestHit(const Ray& ray, double minimumDistance, RayHit* outHitRef,
    RayHit* candidateHitRef, RayQueryWorkspace* workspaceRef) const
{
    return scene.closestHit(ray, minimumDistance, outHitRef, candidateHitRef, workspaceRef);
}

void PreparedSceneIntersector::resolveSurface(const Ray& hitRay, const RayHit& firstHit, int detailMask,
    RayHit* outHitRef) const
{
    scene.resolveSurface(hitRay, firstHit, detailMask, outHitRef);
}

double PreparedSceneIntersector::transmittance(const Ray& ray, double minimumDistance, double maximumDistance,
    RayHit* candidateHitRef, RayQueryWorkspace* workspaceRef, bool recordStatistics) const
{
    return scene.transmittance(ray, minimumDistance, maximumDistance, candidateHitRef, workspaceRef,
        recordStatistics);
}
