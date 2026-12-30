#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <math.h>

#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/surface/BezierPatchSubdivision.h"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"

// Control net over x = i, y = j, so the patch's x and y are 3u and 3v.
static void curvedNet(Vector3Dd net[4][4])
{
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) net[i][j] = Vector3Dd(i, j, 0.6*sin(1.3*i + 0.8*j));
    }
}

TEST(SubdividedBezierPatchTest, EverySubdivisionApproachesTheBezierSurface) {
    // 1. Arrange
    Vector3Dd net[4][4];
    curvedNet(net);
    const BezierPatchSubdivision::Value kinds[5] = {BezierPatchSubdivision::UniformGrid,
        BezierPatchSubdivision::PrecomputedGrid, BezierPatchSubdivision::Adaptive,
        BezierPatchSubdivision::AdaptiveTree, BezierPatchSubdivision::SmoothGrid};
    const int steps[5] = {16, 16, 4, 4, 16};
    for (int k = 0; k < 5; ++k) {
        const SubdividedBezierPatch patch(kinds[k], steps[k], steps[k], 0.001, net);
        for (int s = 0; s < 25; ++s) {
            const double x = 0.3 + 0.1*s, y = 2.7 - 0.09*s;
            const Ray ray = Ray::fromAffine(Vector3Dd(x, y, 5), Vector3Dd(0, 0, -1));
            RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);

            // Action
            const RayFirstHitStatus::Value status = patch.queryFirstHit(ray, RayCrossingQuery(0, Double::POSITIVE_INFINITY), &hit);

            // Assert
            ASSERT_EQ(status, RayFirstHitStatus::Hit);
            const double exact = patch.evaluate(x/3, y/3).z();
            EXPECT_NEAR(hit.getPoint().z(), exact, 0.02);
            // Normals face the u x v side, here +z; the PovRay smooth
            // interpolation can tilt them far from the surface normal.
            EXPECT_GT(hit.getNormal().z(), kinds[k] == BezierPatchSubdivision::SmoothGrid ? 0.0 : 0.5);
            EXPECT_NEAR(hit.getNormal().length(), 1, 1e-9);
        }
    }
}

TEST(SubdividedBezierPatchTest, OpenSurfaceCrossingsAndBounds) {
    // 1. Arrange
    Vector3Dd net[4][4];
    curvedNet(net);
    const SubdividedBezierPatch patch(BezierPatchSubdivision::PrecomputedGrid, 8, 8, 0.1, net);
    const Ray ray = Ray::fromAffine(Vector3Dd(1.4, 1.1, 5), Vector3Dd(0, 0, -1));
    RayCrossingTestCollector crossings;
    RaySolidClassification classification;
    RayHit hit(RayHit::DETAIL_POINT, FALSE);

    // Action
    const RayCrossingSupport::Value support = patch.emitRayCrossings(ray, RayCrossingQuery(0, Double::POSITIVE_INFINITY), crossings);
    const RaySolidQueryStatus::Value solidStatus = patch.classifyRay(ray, RayCrossingQuery(0, Double::POSITIVE_INFINITY), classification);
    const GeometryContainment::Value pointStatus = patch.classifyPoint(Vector3Dd(1, 1, 0), 0);
    const RayFirstHitStatus::Value negativeStart = patch.queryFirstHit(ray, RayCrossingQuery(-1, Double::POSITIVE_INFINITY), &hit);
    const RayFirstHitStatus::Value beforeThePatch = patch.queryFirstHit(ray, RayCrossingQuery(0, 1), &hit);

    // Assert
    ASSERT_EQ(support, RayCrossingSupport::Supported);
    ASSERT_EQ(crossings.roots.size(), 1);
    EXPECT_EQ(solidStatus, RaySolidQueryStatus::Unsupported);
    EXPECT_EQ(pointStatus, GeometryContainment::Unsupported);
    EXPECT_EQ(negativeStart, RayFirstHitStatus::Unsupported);
    EXPECT_EQ(beforeThePatch, RayFirstHitStatus::Miss);

    // Action
    GeometryBounds bounds;
    patch.getBounds(bounds);

    // Assert
    ASSERT_EQ(bounds.getKind(), GeometryBounds::Kind::Finite);
    EXPECT_DOUBLE_EQ(bounds.getMaximum().x(), 3);
    EXPECT_DOUBLE_EQ(bounds.getMinimum().y(), 0);
}

TEST(SubdividedBezierPatchTest, SpentBudgetStopsTheSearch) {
    // 1. Arrange
    Vector3Dd net[4][4];
    curvedNet(net);
    const SubdividedBezierPatch patch(BezierPatchSubdivision::PrecomputedGrid, 8, 8, 0.1, net);
    // A spent budget stops the search.
    double depths[SubdividedBezierPatch::MAXIMUM_HITS];
    Vector3Dd points[SubdividedBezierPatch::MAXIMUM_HITS];
    Vector3Dd normals[SubdividedBezierPatch::MAXIMUM_HITS];

    // Action
    const int withBudget = patch.intersect(Vector3Dd(1.4, 1.1, 5), Vector3Dd(0, 0, -1), 0.001, 0, 32, depths, points, normals);
    const int withSpentBudget = patch.intersect(Vector3Dd(1.4, 1.1, 5), Vector3Dd(0, 0, -1), 0.001, 32, 32, depths, points, normals);

    // Assert
    EXPECT_EQ(withBudget, 1);
    EXPECT_EQ(withSpentBudget, 0);
}

TEST(SubdividedBezierPatchTest, CopyGivesTheSameHit) {
    // 1. Arrange
    Vector3Dd net[4][4];
    curvedNet(net);
    const SubdividedBezierPatch patch(BezierPatchSubdivision::PrecomputedGrid, 8, 8, 0.1, net);
    const Ray ray = Ray::fromAffine(Vector3Dd(1.4, 1.1, 5), Vector3Dd(0, 0, -1));
    Geometry* copy = patch.copyGeometry();
    RayHit copied(RayHit::DETAIL_POINT, FALSE);
    RayHit original(RayHit::DETAIL_POINT, FALSE);

    // Action
    const RayFirstHitStatus::Value copiedStatus = copy->queryFirstHit(ray, RayCrossingQuery(0, Double::POSITIVE_INFINITY), &copied);
    const RayFirstHitStatus::Value originalStatus = patch.queryFirstHit(ray, RayCrossingQuery(0, Double::POSITIVE_INFINITY), &original);

    // Assert
    ASSERT_EQ(copiedStatus, RayFirstHitStatus::Hit);
    ASSERT_EQ(originalStatus, RayFirstHitStatus::Hit);
    EXPECT_EQ(copied.getHitDistance(), original.getHitDistance());
    delete copy;
}

TEST(SubdividedBezierPatchTest, InvalidStepsAndControlPointsAreRejected) {
    // 1. Arrange
    Vector3Dd net[4][4];
    curvedNet(net);

    // Action / Assert
    EXPECT_THROW(SubdividedBezierPatch(BezierPatchSubdivision::UniformGrid, 0, 4, 0.1, net), IllegalArgumentException);
    net[2][1] = Vector3Dd(Double::NaN, 0, 0);
    EXPECT_THROW(SubdividedBezierPatch(BezierPatchSubdivision::Adaptive, 2, 2, 0.1, net), IllegalArgumentException);
}

VITRAL_TEST_MAIN()
