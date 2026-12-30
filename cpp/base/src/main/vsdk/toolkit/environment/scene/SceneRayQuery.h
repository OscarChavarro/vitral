#ifndef __SCENE_RAY_QUERY__
#define __SCENE_RAY_QUERY__

#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.txx"
#include "vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.txx"
#include "vsdk/toolkit/environment/geometry/spatialIndex/PrimitiveRayTest.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialQueryResult.h"
#include "vsdk/toolkit/environment/scene/PreparedScene.h"

/**
The three questions a raytracer asks to a `PreparedScene`. What a hit is
belongs to the integrator, in its `PrimitiveRayTest`: the arithmetic, the
tolerance against self intersections (`minimumT`), the exclusions and the
rule for hits at equal distances.

The queries are templates on the class of the test: with a `final` class the
compiler calls it, or inlines it, without a virtual call per primitive.

`TEST` is a `PrimitiveRayTest`; one test object serves one query, or one
thread, and so does the workspace. The scene is only read.

A grid (`VOXEL_GRID`) may offer a primitive once per cell unless the workspace
has the size of `PreparedScene::getWorkspaceSize`: `allCrossings`, and the tests
that accumulate, need a workspace of that size.
*/
class SceneRayQuery {
  private:
    template <class TEST>
    static SpatialQueryResult trace(const PreparedScene& scene, const Ray& ray, double minimumT, double maximumT,
        SpatialQueryMode mode, TEST& test, SpatialIndexWorkspace& workspace);

    /** A range test as the test of the grid, that offers primitives one by one */
    template <class RANGE_TEST>
    class RangeOfOne {
      private:
        /// BORROW: test of the caller; valid during the call that makes this object; never deleted
        /// here.
        RANGE_TEST& rangeTest;
        const bool anyHit;

      public:
        RangeOfOne(RANGE_TEST& inTest, bool inAnyHit) : rangeTest(inTest), anyHit(inAnyHit) {}
        /// BORROW: `hitTRef`: valid during the call; never deleted here.
        bool test(int primitive, double minimumT, double maximumT, double* hitTRef)
        {
            int position = 0;
            *hitTRef = maximumT;
            return rangeTest.testRange(primitive, 1, minimumT, *hitTRef, anyHit, position);
        }
    };

    template <class RANGE_TEST>
    static SpatialQueryResult traceRanges(const PreparedScene& scene, const Ray& ray, double minimumT,
        double maximumT, SpatialQueryMode mode, RANGE_TEST& test, SpatialIndexWorkspace& workspace);

  public:
    /**
    `closestHit` for a test that answers many primitives at once, in place of
    a call per primitive. It has

        bool testRange(int first, int count, double minimumT, double& inOutBestT, bool anyHit, int& position)

    which tests the primitives at the positions [first, first + count) of
    `PreparedScene::getPrimitiveAt`, in this order (the ties depend on it),
    and gives true if one was accepted: its parameter in `inOutBestT` and its
    position. With `anyHit` it ends at the first one. The scene is WALD2007 or
    BRUTE_FORCE (one range), or a grid (ranges of one primitive).
    */
    template <class RANGE_TEST>
    static SpatialQueryResult closestHitInRanges(const PreparedScene& scene, const Ray& ray, double minimumT,
        double maximumT, RANGE_TEST& test, SpatialIndexWorkspace& workspace)
    {
        return traceRanges(scene, ray, minimumT, maximumT, SpatialQueryMode::CLOSEST_HIT, test, workspace);
    }

    /** `anyHit` with a test of ranges, as in `closestHitInRanges` */
    template <class RANGE_TEST>
    static SpatialQueryResult anyHitInRanges(const PreparedScene& scene, const Ray& ray, double minimumT,
        double maximumT, RANGE_TEST& test, SpatialIndexWorkspace& workspace)
    {
        return traceRanges(scene, ray, minimumT, maximumT, SpatialQueryMode::ANY_HIT, test, workspace);
    }

    /** @return the nearest hit in [minimumT, maximumT] that the test accepts */
    template <class TEST>
    static SpatialQueryResult closestHit(const PreparedScene& scene, const Ray& ray, double minimumT,
        double maximumT, TEST& test, SpatialIndexWorkspace& workspace)
    {
        return trace(scene, ray, minimumT, maximumT, SpatialQueryMode::CLOSEST_HIT, test, workspace);
    }

    /** @return the first hit found that the test accepts: the query ends there */
    template <class TEST>
    static SpatialQueryResult anyHit(const PreparedScene& scene, const Ray& ray, double minimumT,
        double maximumT, TEST& test, SpatialIndexWorkspace& workspace)
    {
        return trace(scene, ray, minimumT, maximumT, SpatialQueryMode::ANY_HIT, test, workspace);
    }

    /**
    Offers to the visitor every primitive the ray may cross, for the queries
    that read all the crossings (CSG, media, filtered shadows). The visitor is
    a test that gathers what it needs and answers false to go on, or true to
    end the visit.
    @return true if the visitor ended the visit
    */
    template <class TEST>
    static bool allCrossings(const PreparedScene& scene, const Ray& ray, double minimumT,
        double maximumT, TEST& visitor, SpatialIndexWorkspace& workspace)
    {
        return trace(scene, ray, minimumT, maximumT, SpatialQueryMode::ANY_HIT, visitor, workspace).hasHit();
    }
};

template <class RANGE_TEST>
inline SpatialQueryResult SceneRayQuery::traceRanges(const PreparedScene& scene, const Ray& ray, double minimumT,
    double maximumT, SpatialQueryMode mode, RANGE_TEST& test, SpatialIndexWorkspace& workspace)
{
    const bool any = mode == SpatialQueryMode::ANY_HIT;
    if ( scene.getIndexMethod() == SceneIndexMethod::WALD2007_BINNED_SAH ) {
        return static_cast<const BinnedSahSpatialIndex*>(scene.getIndex())->queryRangesWith(
            ray, minimumT, maximumT, mode, test, workspace);
    }
    if ( scene.getIndexMethod() == SceneIndexMethod::VOXEL_GRID ) {
        RangeOfOne<RANGE_TEST> single(test, any);
        return trace(scene, ray, minimumT, maximumT, mode, single, workspace);
    }
    double bestT = maximumT;
    int position = 0;
    const int n = scene.getNumberOfPrimitives();
    workspace.addPrimitiveTests(n);
    return n > 0 && test.testRange(0, n, minimumT, bestT, any, position)
        ? SpatialQueryResult(position, bestT) : SpatialQueryResult();
}

template <class TEST>
inline SpatialQueryResult SceneRayQuery::trace(const PreparedScene& scene, const Ray& ray, double minimumT,
    double maximumT, SpatialQueryMode mode, TEST& test, SpatialIndexWorkspace& workspace)
{
    if ( scene.getIndexMethod() == SceneIndexMethod::WALD2007_BINNED_SAH ) {
        return static_cast<const BinnedSahSpatialIndex*>(scene.getIndex())->queryWith(
            ray, minimumT, maximumT, mode, test, workspace);
    }

    // Every primitive, or only the ones a grid can not hold
    const bool grid = scene.getIndexMethod() == SceneIndexMethod::VOXEL_GRID;
    SpatialQueryResult result;
    double bestT = maximumT;
    const int n = grid ? (int)scene.getUnboundedPrimitives().size() : scene.getNumberOfPrimitives();
    for ( int i = 0; i < n; i++ ) {
        const int primitive = grid ? scene.getUnboundedPrimitives().get(i) : i;
        double hitT;
        if ( test.test(primitive, minimumT, bestT, &hitT) ) {
            bestT = hitT;
            result = SpatialQueryResult(primitive, hitT);
            if ( mode == SpatialQueryMode::ANY_HIT ) {
                workspace.addPrimitiveTests(i + 1);
                return result;
            }
        }
    }
    workspace.addPrimitiveTests(n);
    if ( grid ) {
        const SpatialQueryResult gridResult = static_cast<const GridSpatialIndex*>(scene.getIndex())->queryWith(
            ray, minimumT, bestT, mode, test, workspace);
        if ( gridResult.hasHit() ) {
            return gridResult;
        }
    }
    return result;
}

#endif
