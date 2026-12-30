//= References:                                                             =
//= [PERL1989] Perlin, Ken and Hoffert, Eric M. "Hypertexture", Computer    =
//=     Graphics 23(3), SIGGRAPH '89 Proceedings, 1989.                     =
//=     PDF: doc/references/[PERL1989]_*.pdf                                =
//= [HART1989b] Hart, John C., Sandin, Daniel J. and Kauffman, Louis H.     =
//=     "Ray Tracing Deterministic 3-D Fractals", Computer Graphics 23(3),  =
//=     SIGGRAPH '89 Proceedings, 1989.                                     =
//=     PDF: doc/references/[HART1989b]_*.pdf                               =
//= [KALR1989] Kalra, Devendra and Barr, Alan H. "Guaranteed Ray            =
//=     Intersections with Implicit Surfaces", Computer Graphics 23(3),     =
//=     SIGGRAPH '89 Proceedings, 1989.                                     =
//=     PDF: doc/references/[KALR1989]_*.pdf                                =
//= [MITC1990] Mitchell, Don P. "Robust Ray Intersection with Interval      =
//=     Arithmetic", Proceedings of Graphics Interface '90, 1990.           =
//=     PDF: doc/references/[MITC1990]_*.pdf                                =
//= [HART1996a] Hart, John C. "Sphere Tracing: A Geometric Method for the   =
//=     Antialiased Ray Tracing of Implicit Surfaces", The Visual           =
//=     Computer 12, 1996.                                                  =
//=     PDF: doc/references/[HART1996a]_*.pdf                               =
//= [KEIN2014] Keinert, Benjamin, Schaefer, Henry, Korndoerfer, Johann,     =
//=     Ganse, Urs and Stamminger, Marc. "Enhanced Sphere Tracing", Smart   =
//=     Tools & Apps for Graphics (STAG), 2014.                             =
//=     PDF: doc/references/[KEIN2014]_*.pdf                                =
//= [BALI2018] Balint, Csaba and Valasek, Gabor. "Accelerating Sphere       =
//=     Tracing", Eurographics 2018, Short Papers, 2018.                    =
//=     PDF: doc/references/[BALI2018]_*.pdf                                =
//= [GALI2020] Galin, Eric, Guerin, Eric, Paris, Axel and Peytavie, Adrien. =
//=     "Segment Tracing Using Local Lipschitz Bounds", Computer Graphics   =
//=     Forum 39(2), Eurographics 2020, 2020.                               =
//=     PDF: doc/references/[GALI2020]_*.pdf                                =
//= [HANS2022] Hansson Soderlund, Herman, Evans, Alex and Akenine-Moller,   =
//=     Tomas. "Ray Tracing of Signed Distance Function Grids", Journal of  =
//=     Computer Graphics Techniques 11(3), 2022.                           =
//=     PDF: doc/references/[HANS2022]_*.pdf                                =

#ifndef __RAYMARCHING_INTERSECTOR__
#define __RAYMARCHING_INTERSECTOR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/scene/SceneIntersector.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingConfiguration.h"

class SurfaceOctreeSet;
class PreparedSimpleScene;
class RayRootSearch;
class SimpleBody;
class Vector3Dd;

/**
Finds the bodies of a scene by advancing along the ray and asking each body
its signed distance (`SceneSolid::signedDistance`). The bodies without a
distance are not found: see `canMarch`.

A hit is where the ray changes of side, or is about to: into a body seen from
outside, out of a body when the ray starts inside it. The surface data at
that position are those of the body, as in raytracing.

The rays that leave a surface, towards a light, reflected or refracted, start
at a hit of `closestHit`, with the error of the method. If the start is as near
to the surface of a body as that error, it is on the surface: the ray is on the
side where it goes, inside or outside, and that crossing is not a hit.
*/
class RaymarchingIntersector final : public SceneIntersector {
  private:
    /// BORROW: prepared scene of the caller; must outlive this object; never deleted here.
    const PreparedSimpleScene& scene;
    RaymarchingConfiguration configuration;
    /// BORROW: given to the constructor, whose caller keeps it alive; null without pruning.
    const SurfaceOctreeSet* octreesRef;
    double stepSize;
    java::ArrayList<int> bodies; // Those with a distance
    java::ArrayList<GeometryBounds> bounds; // Of each one of `bodies`

    /** What a ray found in a body, and the work it took */
    struct BodyMarch {
        double hitT; // Infinite without a hit
        double abandonedT; // Where the step limit ended the march, or infinite
        long long steps;
        long long evaluations;
        double candidateT; // Best position of an abandoned march, or infinite
        double candidateError; // Its distance, relative to that of a hit

        BodyMarch();
    };

    /** Where and how a ray starts to march towards a body */
    struct MarchStart {
        double nearT;
        double farT;
        double boxExitT; // Infinite if the body has no box
        bool inside; // It looks for the exit of the body
        bool atBox; // It comes from outside the box of the body
    };

    double automaticStepSize() const;
    double tolerance(double t) const;
    double distanceFromEye(const Ray& ray, double t, double eyeDistance) const;
    BodyMarch marchFixedStep(const SimpleBody& body, const Ray& ray, double minimumDistance, double nearT,
        double farT, double bestT, bool startsInside) const;
    BodyMarch marchUnboundingSpheres(const SimpleBody& body, const Ray& ray, double nearT, double farT, double bestT,
        double eyeDistance, bool startsInside, bool startsAtBox) const;
    BodyMarch marchSphereTracing(const SimpleBody& body, const Ray& ray, double nearT, double farT, double bestT,
        double eyeDistance, bool startsInside, bool startsAtBox) const;
    double smoothHit(const SimpleBody& body, const Ray& ray, double t, double firstT, bool inside, double way,
        double eyeDistance, BodyMarch& inoutWork) const;
    BodyMarch marchEnhanced(const SimpleBody& body, const Ray& ray, const MarchStart& start, double bestT,
        double eyeDistance) const;
    BodyMarch marchSegments(const SimpleBody& body, const Ray& ray, const MarchStart& start, double bestT,
        double eyeDistance) const;
    bool solveVoxels(const SimpleBody& body, const Ray& ray, const MarchStart& start, double bestT,
        BodyMarch& outMarch) const;
    BodyMarch marchBody(long int index, const Ray& ray, double minimumDistance, const MarchStart& start,
        double bestT, double eyeDistance) const;
    double positionError(double eyeDistance) const;
    void findStartSide(const SimpleBody& body, const Ray& ray, double error, double maximumT, MarchStart& inoutStart,
        BodyMarch& inoutWork) const;
    bool startMarch(long int index, const Ray& ray, double minimumDistance, double maximumDistance,
        double eyeDistance, MarchStart& outStart, BodyMarch& outWork) const;
    int findNearestBox(const Ray& ray, double minimumDistance) const;
    void searchRoot(int bodyIndex, RayRootSearch& search, const Vector3Dd& origin, const Vector3Dd& direction,
        double firstT, double lastT, BodyMarch& outMarch) const;
    bool marchToRoot(int bodyIndex, const Ray& ray, double nearT, double farT, double bestT,
        BodyMarch& outMarch) const;
    static double distanceToBox(const GeometryBounds& box, const Vector3Dd& position);
    static bool clip(const GeometryBounds& box, const Ray& ray, double& nearT, double& farT);

  public:
    /** Steps of the automatic size that fit in the smallest side of the smallest body */
    static const int STEPS_IN_SMALLEST_BODY = 32;
    /** Automatic size when there are no bodies */
    static constexpr double DEFAULT_STEP_SIZE = 0.01;
    /** Clarity proportion when nobody computed it from the pixels */
    static constexpr double DEFAULT_CLARITY_PROPORTION = 1e-4;
    /** "Three iterations of the fixed-point method are usually sufficient" ([KEIN2014], section 5) */
    static const int SMOOTHING_ITERATIONS = 3;

    /**
    @param scene the bodies to find; it must outlive this object
    @param octreesRef pruned space of the same scene, which the methods that
    isolate roots use to go faster, or null
    */
    /// BORROW: `octreesRef`: kept in attribute `octreesRef` (see its owner); never deleted here.
    RaymarchingIntersector(const PreparedSimpleScene& scene, const RaymarchingConfiguration& configuration,
        const SurfaceOctreeSet* octreesRef = nullptr);

    /** @return true if the body has a signed distance, so it can be drawn */
    static bool canMarch(const SimpleBody& body);

    /** @return the step in use, in world units */
    double getStepSize() const { return stepSize; }

    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `candidateHitRef`, `workspaceRef`: storage of the calling thread; valid during this
    /// call; never deleted here.
    bool closestHit(const Ray& ray, double minimumDistance, RayHit* outHitRef, RayHit* candidateHitRef,
        RayQueryWorkspace* workspaceRef) const override;

    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    void resolveSurface(const Ray& hitRay, const RayHit& firstHit, int detailMask, RayHit* outHitRef) const override;

    /**
    The light that reaches a surface point: the ray marches from the point
    towards the light, by the same method that finds the bodies, and each body
    that it hits removes light as in `PreparedSimpleScene::transmittance`.

    The bodies without a distance are not drawn and give no shadow.
    */
    /// BORROW: `candidateHitRef`, `workspaceRef`: storage of the calling thread; valid during this
    /// call; never deleted here.
    double transmittance(const Ray& ray, double minimumDistance, double maximumDistance,
        RayHit* candidateHitRef, RayQueryWorkspace* workspaceRef, bool recordStatistics) const override;
};

#endif
