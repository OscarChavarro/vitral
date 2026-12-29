#ifndef __SCENE_INTERSECTOR__
#define __SCENE_INTERSECTOR__

class Ray;
class RayHit;
class RayQueryWorkspace;

/**
How the rays of a renderer find the bodies of a scene: the only part that
changes between raytracing and raymarching. The recursion, the shaders and the
materials are the same for every intersector.

The queries are `const` and take their storage from the calling thread.
*/
class SceneIntersector {
  public:
    virtual ~SceneIntersector() {}

    /**
    Nearest body along a ray.
    @param minimumDistance hits up to this distance are ignored: the
    tolerance of the integrator against self intersections
    @param outHitRef receives the distance and what `resolveSurface` needs;
    its instance index is the position of the body in the scene
    @param candidateHitRef scratch
    @return true if there is a hit
    */
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `candidateHitRef`, `workspaceRef`: storage of the calling thread; valid during this
    /// call; never deleted here.
    virtual bool closestHit(const Ray& ray, double minimumDistance, RayHit* outHitRef, RayHit* candidateHitRef,
        RayQueryWorkspace* workspaceRef) const = 0;

    /**
    Computes the surface data of a hit of `closestHit`.
    @param hitRay the traced ray, with the distance of the hit
    @param detailMask data to compute (`RayHit::DETAIL_*`)
    @param outHitRef receives the data, with a material index of the scene
    */
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual void resolveSurface(const Ray& hitRay, const RayHit& firstHit, int detailMask,
        RayHit* outHitRef) const = 0;

    /**
    Fraction of the light that crosses the bodies found between two distances
    of a ray: 0 as soon as one is opaque, and otherwise the product of the
    transmission coefficients of the bodies.
    */
    /// BORROW: `candidateHitRef`, `workspaceRef`: storage of the calling thread; valid during this
    /// call; never deleted here.
    virtual double transmittance(const Ray& ray, double minimumDistance, double maximumDistance,
        RayHit* candidateHitRef, RayQueryWorkspace* workspaceRef, bool recordStatistics) const = 0;
};

#endif
