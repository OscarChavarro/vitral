#ifndef __PREPARED_SIMPLE_SCENE__
#define __PREPARED_SIMPLE_SCENE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/scene/PreparedScene.h"
#include "vsdk/toolkit/environment/scene/SurfaceAppearance.h"

class Ray;
class RayHit;
class RayQueryWorkspace;
class SimpleBody;

/**
The bodies of a `SimpleScene` as a `PreparedScene`, primitive i being body i,
with the table that gives the appearance of each material index.

With `VOXEL_GRID`, `transmittance` needs a workspace of the size of the scene,
that `RayQueryWorkspace` does not have: use the other methods for bodies.

Immutable: it holds the state of the bodies when it was built, and
`isUpToDate` tells whether they are still the same. The bodies are borrowed.
*/
class PreparedSimpleScene {
  private:
    // The tables are read for every ray by all the threads, while neighbouring
    // heap blocks are written by some of them: the padding keeps those writes
    // off these cache lines (false sharing cost 20% of the time of a scene
    // with 72 threads).
    static constexpr int CACHE_LINE_BYTES = 64;
    char isolationBefore[CACHE_LINE_BYTES];
    PreparedScene scene;
    /// ARENA: bodies of the list given to the constructor, owned by the scene; they must outlive
    /// this table; never deleted here.
    java::ArrayList<SimpleBody*> bodies;
    java::ArrayList<long long> bodyVersions;
    java::ArrayList<SurfaceAppearance> appearances;
    java::ArrayList<double> spheres; // Center and radius of each body of type SPHERE
    char isolationAfter[CACHE_LINE_BYTES];

  public:
    /** Types of the primitives: how the ray test of the body is answered */
    static const int BODY = 0; // By the body itself
    static const int SPHERE = 1; // With the table of spheres

    explicit PreparedSimpleScene(const java::ArrayList<SimpleBody*>& inBodies,
        SceneIndexMethod indexMethod = SceneIndexMethod::BRUTE_FORCE);

    const PreparedScene& getScene() const { return scene; }
    int getNumberOfBodies() const { return (int)bodies.size(); }
    /// BORROW (return): element of `bodies`; never deleted by the caller.
    SimpleBody* getBody(int i) const { return bodies.get(i); }
    /** @return true if a body of type SPHERE is hit in [0, infinity), at `t` */
    bool hitSphere(int body, const Ray& ray, double& t) const;
    int getNumberOfAppearances() const { return (int)appearances.size(); }

    /** @return the appearance of a material index of this scene */
    const SurfaceAppearance& getAppearance(int materialIndex) const { return appearances.get(materialIndex); }

    /** @return the appearance of the body itself (not of its CSG leaves) */
    const SurfaceAppearance& getBodyAppearance(int body) const
    {
        return appearances.get(scene.getFirstMaterialIndex(body));
    }

    /** @return true if `currentBodies` are these bodies, unmodified */
    bool isUpToDate(const java::ArrayList<SimpleBody*>& currentBodies) const;

    /**
    Nearest body along a ray.
    @param minimumDistance hits up to this distance are ignored: the
    tolerance of the integrator against self intersections
    @param outHitRef receives the distance and the body, mesh and triangle
    indices of the hit (see `resolveSurface` for its surface data)
    @param candidateHitRef scratch
    @return true if there is a hit
    */
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `candidateHitRef`, `workspaceRef`: storage of the calling thread; valid during this
    /// call; never deleted here.
    bool closestHit(const Ray& ray, double minimumDistance, RayHit* outHitRef, RayHit* candidateHitRef,
        RayQueryWorkspace* workspaceRef) const;

    /**
    Computes the surface data of a hit of `closestHit`.
    @param hitRay the traced ray, with the distance of the hit
    @param detailMask data to compute (`RayHit::DETAIL_*`)
    @param outHitRef receives the data, with a material index of this scene
    @param ofSignedDistance true for a hit on the surface that
    `Geometry::signedDistance` describes
    */
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    void resolveSurface(const Ray& hitRay, const RayHit& firstHit, int detailMask, RayHit* outHitRef,
        bool ofSignedDistance = false) const;

    /**
    Fraction of the light that crosses the bodies found between two distances
    of a ray: 0 as soon as one is opaque, and otherwise the product of the
    transmission coefficients of the bodies.
    */
    /// BORROW: `candidateHitRef`, `workspaceRef`: storage of the calling thread; valid during this
    /// call; never deleted here.
    double transmittance(const Ray& ray, double minimumDistance, double maximumDistance,
        RayHit* candidateHitRef, RayQueryWorkspace* workspaceRef, bool recordStatistics) const;
};

#endif
