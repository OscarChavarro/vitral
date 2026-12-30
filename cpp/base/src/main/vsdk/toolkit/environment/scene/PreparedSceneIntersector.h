#ifndef __PREPARED_SCENE_INTERSECTOR__
#define __PREPARED_SCENE_INTERSECTOR__

#include "vsdk/toolkit/environment/scene/SceneIntersector.h"

class PreparedSimpleScene;

/**
The intersections of classic raytracing: each body solves its own equation, as
`PreparedSimpleScene` asks it.

It is an object apart, and not a base class of the scene, because its virtual
table pointer would lie outside the padding that isolates the tables of
`PreparedSimpleScene` from the writes of other threads.
*/
class PreparedSceneIntersector final : public SceneIntersector {
  private:
    /// BORROW: prepared scene of the caller; must outlive this object; never deleted here.
    const PreparedSimpleScene& scene;

  public:
    /**
    @param scene the bodies to intersect; it must outlive this object
    */
    explicit PreparedSceneIntersector(const PreparedSimpleScene& scene);

    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `candidateHitRef`, `workspaceRef`: storage of the calling thread; valid during this
    /// call; never deleted here.
    bool closestHit(const Ray& ray, double minimumDistance, RayHit* outHitRef, RayHit* candidateHitRef,
        RayQueryWorkspace* workspaceRef) const override;

    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    void resolveSurface(const Ray& hitRay, const RayHit& firstHit, int detailMask, RayHit* outHitRef) const override;

    /// BORROW: `candidateHitRef`, `workspaceRef`: storage of the calling thread; valid during this
    /// call; never deleted here.
    double transmittance(const Ray& ray, double minimumDistance, double maximumDistance,
        RayHit* candidateHitRef, RayQueryWorkspace* workspaceRef, bool recordStatistics) const override;
};

#endif
