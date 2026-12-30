#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialGroupTree.h"
#include "vsdk/toolkit/environment/scene/PreparedScene.h"
#include "vsdk/toolkit/environment/scene/SceneRayQuery.h"

// The queries of a scene of boxes and planes: with any index they have to give
// the answers of a loop over all the primitives.

namespace {

const int NUMBER_OF_BOXES = 80;
const int NUMBER_OF_PLANES = 2;
const int TOTAL = NUMBER_OF_BOXES + NUMBER_OF_PLANES;

enum Index { BRUTE_FORCE, BINNED_SAH, GRID, GRID_OF_GROUPS, NUMBER_OF_INDEXES };

// Boxes 0 to 79, in two halves of the space, and the planes z = -12 and z = 12, which have no bounds
class BoxesAndPlanes {
  private:
    java::ArrayList<double> boxes;

  public:
    explicit BoxesAndPlanes(java::Random &random)
    {
        for ( int i = 0; i < NUMBER_OF_BOXES; i++ ) {
            double low[3];
            for ( int k = 0; k < 3; k++ ) {
                low[k] = 9*random.nextDouble();
            }
            low[0] -= i < NUMBER_OF_BOXES/2 ? 10 : 0;
            for ( int k = 0; k < 6; k++ ) {
                boxes.add(k < 3 ? low[k] : low[k - 3] + 0.1 + 0.8*random.nextDouble());
            }
        }
    }

    const double *getBox(const int i) const { return &boxes.get(6*i); }

    // Parameter where the ray enters the primitive, or -1
    double enter(const int primitive, const Ray &ray) const
    {
        const double o[3] = {ray.getOrigin().x(), ray.getOrigin().y(), ray.getOrigin().z()};
        const double d[3] = {ray.getDirection().x(), ray.getDirection().y(), ray.getDirection().z()};
        if ( primitive >= NUMBER_OF_BOXES ) {
            return ((primitive == NUMBER_OF_BOXES ? -12 : 12) - o[2])/d[2];
        }
        double nearT = -1e30;
        double farT = 1e30;
        for ( int k = 0; k < 3; k++ ) {
            const double a = (getBox(primitive)[k] - o[k])/d[k];
            const double b = (getBox(primitive)[3 + k] - o[k])/d[k];
            nearT = java::Math::max(nearT, java::Math::min(a, b));
            farT = java::Math::min(farT, java::Math::max(a, b));
        }
        return nearT <= farT ? nearT : -1;
    }

    // The primitives have the type 0 (boxes) or 1 (planes)
    void prepare(PreparedScene &scene, const int index) const
    {
        for ( int i = 0; i < TOTAL; i++ ) {
            scene.addPrimitive(i < NUMBER_OF_BOXES ? 0 : 1, i < NUMBER_OF_BOXES ? getBox(i) : nullptr, 10*i);
        }
        if ( index == GRID_OF_GROUPS ) {
            // A group for each half, too large for a cell, with half of its boxes in another group
            static const double WORLD[6] = {-10, 0, 0, 10, 10, 10};
            static const double HALVES[2][6] = {{-10, 0, 0, 0, 10, 10}, {0, 0, 0, 10, 10, 10}};
            SpatialGroupTree groups(boxes, WORLD);
            for ( int half = 0; half < 2; half++ ) {
                const int outer = groups.addGroup(0, HALVES[half]);
                const int inner = groups.addGroup(outer, HALVES[half]);
                for ( int i = 0; i < NUMBER_OF_BOXES/2; i++ ) {
                    groups.addPrimitive(i % 2 == 0 ? outer : inner, half*NUMBER_OF_BOXES/2 + i);
                }
            }
            scene.buildGridIndex(groups);
        }
        else {
            scene.buildIndex(index == GRID ? SceneIndexMethod::VOXEL_GRID :
                index == BINNED_SAH ? SceneIndexMethod::WALD2007_BINNED_SAH : SceneIndexMethod::BRUTE_FORCE);
        }
    }
};

class EnterTest {
  private:
    const BoxesAndPlanes &world;
    const Ray &ray;

  public:
    EnterTest(const BoxesAndPlanes &inWorld, const Ray &inRay) : world(inWorld), ray(inRay) {}

    bool test(int primitive, double minimumT, double maximumT, double *hitT)
    {
        const double t = world.enter(primitive, ray);
        if ( t < minimumT || t > maximumT ) {
            return false;
        }
        *hitT = t;
        return true;
    }
};

// Counts how many times each primitive that the ray enters is offered, and ends at the given one
class CrossingVisitor {
  private:
    EnterTest enterTest;
    const int last;

  public:
    int offers[TOTAL];

    CrossingVisitor(const BoxesAndPlanes &world, const Ray &ray, const int inLast) :
        enterTest(world, ray), last(inLast), offers()
    {
    }

    bool test(int primitive, double minimumT, double maximumT, double *hitT)
    {
        if ( !enterTest.test(primitive, minimumT, maximumT, hitT) ) {
            return false;
        }
        offers[primitive]++;
        return primitive == last;
    }
};

// Tests the positions of a range by runs of one type, as the raytracers do
class RangeEnterTest {
  private:
    const PreparedScene &scene;
    EnterTest enterTest;

  public:
    int wrongRuns;

    RangeEnterTest(const PreparedScene &inScene, const BoxesAndPlanes &world, const Ray &ray) :
        scene(inScene), enterTest(world, ray), wrongRuns(0)
    {
    }

    bool testRange(int first, int count, double minimumT, double &inOutBestT, bool anyHit, int &position)
    {
        bool found = false;
        int runEnd = first;
        for ( int i = first; i < first + count && !(anyHit && found); i++ ) {
            if ( i == runEnd ) {
                runEnd = scene.getRunEnd(i);
            }
            if ( runEnd <= i || scene.getType(scene.getPrimitiveAt(i)) != scene.getType(scene.getPrimitiveAt(java::Math::min(runEnd, first + count) - 1)) ) {
                wrongRuns++;
                runEnd = i + 1;
            }
            double hitT;
            if ( enterTest.test(scene.getPrimitiveAt(i), minimumT, inOutBestT, &hitT) ) {
                found = true;
                inOutBestT = hitT;
                position = i;
            }
        }
        return found;
    }
};

// Not normalized, and never parallel to an axis
Ray
randomRay(java::Random &random)
{
    double c[6];
    for ( int i = 0; i < 6; i++ ) {
        c[i] = random.nextDouble();
    }
    return Ray::fromAffine(Vector3Dd(24*c[0] - 12, 14*c[1] - 2, 14*c[2] - 2),
        Vector3Dd(2*c[3] - 1, 2*c[4] - 1, 2*c[5] - 1));
}

}

TEST(SceneRayQueryTest, given_anyIndex_when_queried_then_theAnswersAreTheOnesOfALoop)
{
    java::Random random(5);
    const BoxesAndPlanes world(random);

    for ( int index = 0; index < NUMBER_OF_INDEXES; index++ ) {
        SCOPED_TRACE(index);
        PreparedScene scene;
        world.prepare(scene, index);
        SpatialIndexWorkspace workspace(scene.getWorkspaceSize());
        int boxHits = 0;
        int planeHits = 0;
        int misses = 0;

        for ( int k = 0; k < 1000; k++ ) {
            // 1. Arrange
            const Ray ray = randomRay(random);
            const double maximumT = k % 4 == 0 ? 3 : 1000;
            int expected = -1;
            double expectedT = maximumT;
            int crossings = 0;
            for ( int i = 0; i < TOTAL; i++ ) {
                const double t = world.enter(i, ray);
                crossings += t >= 0.01 && t <= maximumT ? 1 : 0;
                if ( t >= 0.01 && t <= expectedT ) {
                    expected = i;
                    expectedT = t;
                }
            }
            EnterTest test(world, ray);
            RangeEnterTest rangeTest(scene, world, ray);
            CrossingVisitor all(world, ray, -1);
            CrossingVisitor upToTheNearest(world, ray, expected);

            // Action
            const SpatialQueryResult closest =
                SceneRayQuery::closestHit(scene, ray, 0.01, maximumT, test, workspace);
            const SpatialQueryResult any = SceneRayQuery::anyHit(scene, ray, 0.01, maximumT, test, workspace);
            const SpatialQueryResult closestInRanges =
                SceneRayQuery::closestHitInRanges(scene, ray, 0.01, maximumT, rangeTest, workspace);
            const SpatialQueryResult anyInRanges =
                SceneRayQuery::anyHitInRanges(scene, ray, 0.01, maximumT, rangeTest, workspace);
            const bool ended = SceneRayQuery::allCrossings(scene, ray, 0.01, maximumT, all, workspace);
            const bool endedAtTheNearest =
                SceneRayQuery::allCrossings(scene, ray, 0.01, maximumT, upToTheNearest, workspace);

            // Assert
            ASSERT_EQ(expected >= 0, closest.hasHit());
            ASSERT_EQ(expected >= 0, any.hasHit());
            ASSERT_EQ(expected >= 0, closestInRanges.hasHit());
            ASSERT_EQ(expected >= 0, anyInRanges.hasHit());
            ASSERT_EQ(0, rangeTest.wrongRuns);
            ASSERT_FALSE(ended);
            ASSERT_EQ(expected >= 0, endedAtTheNearest);
            if ( expected >= 0 ) {
                ASSERT_EQ(expected, closest.getPrimitive());
                ASSERT_EQ(expectedT, closest.getParameter());
                ASSERT_EQ(world.enter(any.getPrimitive(), ray), any.getParameter());
                ASSERT_EQ(1, upToTheNearest.offers[expected]);
                ASSERT_EQ(expected, closestInRanges.getPrimitive());
                ASSERT_EQ(expectedT, closestInRanges.getParameter());
                ASSERT_EQ(world.enter(anyInRanges.getPrimitive(), ray), anyInRanges.getParameter());
            }
            int offered = 0;
            for ( int i = 0; i < TOTAL; i++ ) {
                ASSERT_LE(all.offers[i], 1);
                offered += all.offers[i];
            }
            ASSERT_EQ(crossings, offered);
            boxHits += expected >= 0 && expected < NUMBER_OF_BOXES ? 1 : 0;
            planeHits += expected >= NUMBER_OF_BOXES ? 1 : 0;
            misses += expected < 0 ? 1 : 0;
        }

        EXPECT_GT(boxHits, 20);
        EXPECT_GT(planeHits, 20);
        EXPECT_GT(misses, 20);
    }
}

TEST(SceneRayQueryTest, given_preparedPrimitives_when_read_then_theyKeepTheirDataWithAnyIndex)
{
    java::Random random(6);
    const BoxesAndPlanes world(random);

    for ( int index = 0; index < NUMBER_OF_INDEXES; index++ ) {
        SCOPED_TRACE(index);
        // 1. Arrange
        PreparedScene scene;

        // Action
        world.prepare(scene, index);

        // Assert
        ASSERT_EQ(TOTAL, scene.getNumberOfPrimitives());
        ASSERT_EQ(2, scene.getUnboundedPrimitives().size());
        EXPECT_EQ(80, scene.getUnboundedPrimitives().get(0));
        EXPECT_EQ(81, scene.getUnboundedPrimitives().get(1));
        bool found[TOTAL] = {};
        for ( int i = 0; i < TOTAL; i++ ) {
            EXPECT_EQ(i < NUMBER_OF_BOXES, scene.isBounded(i));
            EXPECT_EQ(10*i, scene.getFirstMaterialIndex(i));
            found[scene.getPrimitiveAt(i)] = true;
            // A run has primitives of one type, and ends where the type changes
            const int type = scene.getType(scene.getPrimitiveAt(i));
            int end = i + 1;
            while ( end < TOTAL && scene.getType(scene.getPrimitiveAt(end)) == type ) {
                end++;
            }
            EXPECT_EQ(end, java::Math::min(scene.getRunEnd(i), TOTAL));
        }
        for ( int i = 0; i < TOTAL; i++ ) {
            EXPECT_TRUE(found[i]) << i;
        }
    }
}

// The index accounts for its tables: a box takes at least its item and its place in a cell
TEST(SceneRayQueryTest, given_aGrid_when_measured_then_itsSizeHasItsItems)
{
    // 1. Arrange
    java::Random random(7);
    const BoxesAndPlanes world(random);
    PreparedScene scene;
    world.prepare(scene, GRID);
    const GridSpatialIndex *grid = dynamic_cast<const GridSpatialIndex *>(scene.getIndex());
    ASSERT_NE(nullptr, grid);

    // Action
    const int size = grid->getSizeInBytes();

    // Assert
    EXPECT_EQ(NUMBER_OF_BOXES, grid->getNumberOfItems());
    EXPECT_GT(size, NUMBER_OF_BOXES*3*4);
    EXPECT_LT(size, 100000);
}
