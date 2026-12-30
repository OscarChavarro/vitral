#include <cmath>
#include <string>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"

// Control net over x = i, y = j, so the patch's x and y are 3u and 3v.
static void curvedNet(Vector3Dd (&net)[4][4])
{
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) net[i][j] = Vector3Dd(i, j, 0.6*std::sin(1.3*i + 0.8*j));
    }
}

TEST(SubdividedBezierPatchTest, EverySubdivisionApproachesTheBezierSurface) {
    // 1. Arrange
    Vector3Dd net[4][4];
    const BezierPatchSubdivision kinds[5] = {BezierPatchSubdivision::UniformGrid,
        BezierPatchSubdivision::PrecomputedGrid, BezierPatchSubdivision::Adaptive,
        BezierPatchSubdivision::AdaptiveTree, BezierPatchSubdivision::SmoothGrid};
    const int steps[5] = {16, 16, 4, 4, 16};

    // Action
    curvedNet(net);

    // Action / Assert
    for (int k = 0; k < 5; ++k) {
        const SubdividedBezierPatch patch(kinds[k], steps[k], steps[k], 0.001, net);
        for (int s = 0; s < 25; ++s) {
            const double x = 0.3 + 0.1*s, y = 2.7 - 0.09*s;
            const Ray ray = Ray::fromAffine(Vector3Dd(x, y, 5), Vector3Dd(0, 0, -1));
            RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
            ASSERT_EQ(patch.queryFirstHit(ray, RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), &hit),
                RayFirstHitStatus::Hit) << k << " " << s;
            const double exact = patch.evaluate(x/3, y/3).z();
            EXPECT_NEAR(hit.getPoint().z(), exact, 0.02) << k << " " << s;
            // Normals face the u x v side, here +z; the PovRay smooth
            // interpolation can tilt them far from the surface normal.
            EXPECT_GT(hit.getNormal().z(), kinds[k] == BezierPatchSubdivision::SmoothGrid ? 0.0 : 0.5) << k << " " << s;
            EXPECT_NEAR(hit.getNormal().length(), 1, 1e-9);
        }
    }
}

TEST(SubdividedBezierPatchTest, OpenSurfaceCrossingsBoundsAndBudget) {
    // 1. Arrange
    Vector3Dd net[4][4];
    const Ray ray = Ray::fromAffine(Vector3Dd(1.4, 1.1, 5), Vector3Dd(0, 0, -1));
    RayCrossingTestCollector crossings;
    RaySolidClassification classification;
    RayHit hit(RayHit::DETAIL_POINT, false);
    GeometryBounds bounds;
    // A spent budget stops the search.
    double depths[SubdividedBezierPatch::MAXIMUM_HITS];
    Vector3Dd points[SubdividedBezierPatch::MAXIMUM_HITS];
    Vector3Dd normals[SubdividedBezierPatch::MAXIMUM_HITS];
    RayHit copied(RayHit::DETAIL_POINT, false);
    RayHit original(RayHit::DETAIL_POINT, false);

    // Action
    curvedNet(net);
    const SubdividedBezierPatch patch(BezierPatchSubdivision::PrecomputedGrid, 8, 8, 0.1, net);
    const RayCrossingSupport support =
        patch.emitRayCrossings(ray, RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), crossings);
    const RaySolidQueryStatus status1 =
        patch.classifyRay(ray, RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), classification);
    const GeometryContainment containment = patch.classifyPoint(Vector3Dd(1, 1, 0), 0);
    const RayFirstHitStatus status2 =
        patch.queryFirstHit(ray, RayCrossingQuery(-1, java::Double::POSITIVE_INFINITY), &hit);
    const RayFirstHitStatus status3 = patch.queryFirstHit(ray, RayCrossingQuery(0, 1), &hit);
    patch.getBounds(bounds);
    const int intersects1 =
        patch.intersect(Vector3Dd(1.4, 1.1, 5), Vector3Dd(0, 0, -1), 0.001, 0, 32, depths, points, normals);
    const int intersects2 =
        patch.intersect(Vector3Dd(1.4, 1.1, 5), Vector3Dd(0, 0, -1), 0.001, 32, 32, depths, points, normals);
    Geometry* copy = patch.copyGeometry();
    const RayFirstHitStatus status4 =
        copy->queryFirstHit(ray, RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), &copied);
    const RayFirstHitStatus status5 =
        patch.queryFirstHit(ray, RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), &original);

    // Assert
    ASSERT_EQ(support, RayCrossingSupport::Supported);
    ASSERT_EQ(crossings.roots.size(), 1);
    EXPECT_EQ(status1, RaySolidQueryStatus::Unsupported);
    EXPECT_EQ(containment, GeometryContainment::Unsupported);
    EXPECT_EQ(status2, RayFirstHitStatus::Unsupported);
    EXPECT_EQ(status3, RayFirstHitStatus::Miss);
    ASSERT_EQ(bounds.getKind(), GeometryBounds::Kind::Finite);
    EXPECT_DOUBLE_EQ(bounds.getMaximum().x(), 3);
    EXPECT_DOUBLE_EQ(bounds.getMinimum().y(), 0);
    EXPECT_EQ(intersects1, 1);
    EXPECT_EQ(intersects2, 0);
    ASSERT_EQ(status4, RayFirstHitStatus::Hit);
    ASSERT_EQ(status5, RayFirstHitStatus::Hit);
    EXPECT_EQ(copied.getHitDistance(), original.getHitDistance());
    delete copy;

    // Action / Assert
    EXPECT_THROW(SubdividedBezierPatch(BezierPatchSubdivision::UniformGrid, 0, 4, 0.1, net), java::IllegalArgumentException);

    net[2][1] = Vector3Dd(java::Double::NaN, 0, 0);
    EXPECT_THROW(SubdividedBezierPatch(BezierPatchSubdivision::Adaptive, 2, 2, 0.1, net), java::IllegalArgumentException);
}

static const BezierPatchSubdivision ALL_SUBDIVISIONS[5] = {BezierPatchSubdivision::UniformGrid,
    BezierPatchSubdivision::PrecomputedGrid, BezierPatchSubdivision::Adaptive,
    BezierPatchSubdivision::AdaptiveTree, BezierPatchSubdivision::SmoothGrid};
static const int ALL_STEPS[5] = {16, 16, 4, 4, 16};

// Turns the axes: x to y, y to z and z to x
static Vector3Dd turned(const Vector3Dd& v, int turns)
{
    return turns == 0 ? v : turned(Vector3Dd(v.z(), v.x(), v.y()), turns - 1);
}

TEST(SubdividedBezierPatchTest, given_aPatchTurnedToOtherAxis_when_hit_then_theHitIsTurnedToo) {
    // 1. Arrange
    Vector3Dd net[4][4];
    curvedNet(net);

    for (int k = 0; k < 5; ++k) {
        const SubdividedBezierPatch patch(ALL_SUBDIVISIONS[k], ALL_STEPS[k], ALL_STEPS[k], 0.001, net);
        for (int turns = 1; turns < 3; ++turns) {
            Vector3Dd turnedNet[4][4];
            for (int i = 0; i < 16; ++i) turnedNet[i/4][i%4] = turned(net[i/4][i%4], turns);
            const SubdividedBezierPatch turnedPatch(ALL_SUBDIVISIONS[k], ALL_STEPS[k], ALL_STEPS[k], 0.001, turnedNet);
            for (int s = 0; s < 49; ++s) {
                const Vector3Dd origin(0.137 + 0.4*(s%7), 0.171 + 0.4*(s/7), 5);
                const Vector3Dd direction(0.05, -0.03, -1);
                RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
                RayHit turnedHit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
                const RayCrossingQuery query(0, java::Double::POSITIVE_INFINITY);

                // Action
                const RayFirstHitStatus status = patch.queryFirstHit(Ray::fromAffine(origin, direction), query, &hit);
                const RayFirstHitStatus turnedStatus = turnedPatch.queryFirstHit(
                    Ray::fromAffine(turned(origin, turns), turned(direction, turns)), query, &turnedHit);

                // Assert
                ASSERT_EQ(RayFirstHitStatus::Hit, status) << k << " " << s;
                ASSERT_EQ(status, turnedStatus) << k << " " << turns << " " << s;
                EXPECT_NEAR(0, turned(hit.getPoint(), turns).subtract(turnedHit.getPoint()).length(), 1e-9);
                // The interpolated normal of the smooth grid is not the same one in each axis
                if (ALL_SUBDIVISIONS[k] != BezierPatchSubdivision::SmoothGrid) {
                    EXPECT_NEAR(0, turned(hit.getNormal(), turns).subtract(turnedHit.getNormal()).length(), 1e-6);
                }
                EXPECT_NEAR(1, turnedHit.getNormal().length(), 1e-6);
            }
        }
    }
}

// Triangular patches: the four points of a side are the same one
TEST(SubdividedBezierPatchTest, given_aPatchWithACollapsedSide_when_hit_then_theHitIsOnTheSurface) {
    for (int side = 0; side < 4; ++side) {
        // 1. Arrange
        // x = 3a and y = 3ab, with a and b the parameters u and v, or 1 - u...
        Vector3Dd net[4][4];
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) {
                const int a = side == 0 ? i : side == 1 ? 3 - i : side == 2 ? j : 3 - j;
                const int b = side < 2 ? j : i;
                net[i][j] = Vector3Dd(a, a*b/3.0, 0.2*a*std::sin(0.9*b));
            }
        }
        for (int k = 0; k < 5; ++k) {
            const SubdividedBezierPatch patch(ALL_SUBDIVISIONS[k], ALL_STEPS[k], ALL_STEPS[k], 0.001, net);
            for (int s = 0; s < 9; ++s) {
                const double a = 0.22 + 0.3*(s%3);
                const double b = 0.17 + 0.3*(s/3);
                const double first = side % 2 == 0 ? a : 1 - a;
                const Vector3Dd exact = side < 2 ? patch.evaluate(first, b) : patch.evaluate(b, first);
                RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);

                // Action
                const RayFirstHitStatus status = patch.queryFirstHit(
                    Ray::fromAffine(Vector3Dd(exact.x(), exact.y(), 5), Vector3Dd(0, 0, -1)),
                    RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), &hit);

                // Assert
                ASSERT_EQ(RayFirstHitStatus::Hit, status) << side << " " << k << " " << s;
                EXPECT_NEAR(exact.z(), hit.getPoint().z(), 0.02) << side << " " << k << " " << s;
                EXPECT_NEAR(1, hit.getNormal().length(), 1e-9);
            }
        }
    }
}

TEST(SubdividedBezierPatchTest, given_aPatchOfASinglePoint_when_queried_then_thereIsNoHit) {
    // 1. Arrange
    Vector3Dd net[4][4];
    for (int i = 0; i < 16; ++i) net[i/4][i%4] = Vector3Dd(1, 2, 3);

    for (int k = 0; k < 5; ++k) {
        const SubdividedBezierPatch patch(ALL_SUBDIVISIONS[k], 2, 2, 0.001, net);

        // Action
        const RayFirstHitStatus status = patch.queryFirstHit(
            Ray::fromAffine(Vector3Dd(1, 2, 5), Vector3Dd(0, 0, -1)),
            RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), nullptr);

        // Assert
        EXPECT_EQ(RayFirstHitStatus::Miss, status) << k;
        EXPECT_NEAR(0, patch.evaluate(0.3, 0.6).subtract(Vector3Dd(1, 2, 3)).length(), 1e-12);
    }
}

TEST(SubdividedBezierPatchTest, given_aPatch_when_assigned_then_itIsReplaced) {
    // 1. Arrange
    Vector3Dd net[4][4];
    Vector3Dd farNet[4][4];
    curvedNet(net);
    for (int i = 0; i < 16; ++i) farNet[i/4][i%4] = net[i/4][i%4].add(Vector3Dd(100, 0, 0));
    const Ray ray = Ray::fromAffine(Vector3Dd(1.4, 1.1, 5), Vector3Dd(0, 0, -1));

    for (int k = 0; k < 5; ++k) {
        const SubdividedBezierPatch patch(ALL_SUBDIVISIONS[k], ALL_STEPS[k], 3, 0.002, net);
        SubdividedBezierPatch assigned(BezierPatchSubdivision::UniformGrid, 2, 2, 0.5, farNet);
        ASSERT_FALSE(assigned.doIntersectionFirstHit(ray, nullptr));

        // Action
        assigned = patch;

        // Assert
        RayHit hit;
        RayHit assignedHit;
        EXPECT_EQ(ALL_STEPS[k], assigned.getUSteps());
        EXPECT_EQ(3, assigned.getVSteps());
        EXPECT_EQ(0.002, assigned.getFlatness());
        EXPECT_EQ(net[2][1], assigned.getControlPoint(2, 1));
        ASSERT_TRUE(patch.doIntersectionFirstHit(ray, &hit)) << k;
        ASSERT_TRUE(assigned.doIntersectionFirstHit(ray, &assignedHit)) << k;
        EXPECT_EQ(hit.getHitDistance(), assignedHit.getHitDistance());
    }
}

TEST(SubdividedBezierPatchTest, given_aBoundary_when_itsDetailIsAsked_then_itIsTheOneOfTheFirstHit) {
    // 1. Arrange
    Vector3Dd net[4][4];
    curvedNet(net);
    const Ray ray = Ray::fromAffine(Vector3Dd(1.4, 1.1, 5), Vector3Dd(0.1, 0, -2));

    for (int k = 0; k < 5; ++k) {
        SCOPED_TRACE(k);
        const SubdividedBezierPatch patch(ALL_SUBDIVISIONS[k], ALL_STEPS[k], ALL_STEPS[k], 0.001, net);
        const SubdividedBezierPatch other(patch);
        RayHit first(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
        RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, true);
        RayHit reversedHit(RayHit::DETAIL_NORMAL, false);
        RayBoundary boundary;
        ASSERT_EQ(RayFirstHitStatus::Hit, patch.queryFirstHit(ray,
            RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), &first, &boundary));
        RayBoundary reversed(boundary);
        RayBoundary displaced(boundary);
        reversed.setNormalReversed(!boundary.isNormalReversed());
        displaced.setT(displaced.getT() + 0.5);

        // Action
        const RayFirstHitStatus status = patch.querySurfaceDetail(ray, boundary, &hit);
        const RayFirstHitStatus reversedStatus = patch.querySurfaceDetail(ray, reversed, &reversedHit);

        // Assert
        ASSERT_EQ(RayFirstHitStatus::Hit, status);
        EXPECT_EQ(first.getHitDistance(), hit.getHitDistance());
        EXPECT_EQ(first.getPoint(), hit.getPoint());
        EXPECT_EQ(first.getNormal(), hit.getNormal());
        ASSERT_NE(nullptr, hit.getRay());
        EXPECT_EQ(first.getHitDistance(), hit.getRay()->getT());
        ASSERT_EQ(RayFirstHitStatus::Hit, reversedStatus);
        EXPECT_NEAR(0, reversedHit.getNormal().add(hit.getNormal()).length(), 1e-12);
        EXPECT_EQ(RayFirstHitStatus::Indeterminate, patch.querySurfaceDetail(ray, displaced, &hit));
        EXPECT_EQ(RayFirstHitStatus::InvalidInput, other.querySurfaceDetail(ray, boundary, &hit));
        EXPECT_EQ(RayFirstHitStatus::InvalidInput, patch.querySurfaceDetail(ray, boundary, nullptr));
        EXPECT_EQ(RayFirstHitStatus::Indeterminate, patch.querySurfaceDetail(
            Ray::fromAffine(Vector3Dd(50, 1, 5), Vector3Dd(0, 0, -1)), boundary, &hit));
        EXPECT_FALSE(hit.hasHitDistance());
    }
}

// Heights and normals that bezier.c of POV-Ray 1.0 (Bicubic_Patch, K&R C)
// computes for this net and these rays: the patch has to give the same bits
TEST(SubdividedBezierPatchTest, given_aPatch_when_hit_then_theResultIsTheOneOfPovRay) {
    // 1. Arrange
    static const double HEIGHTS[4][4] = {{0, 0.5, -0.5, 0}, {0.5, -0.5, 0.5, 0}, {-0.5, 0.5, 1, -0.5}, {0, -0.5, 0, 0.5}};
    static const double X[2] = {1.25, 2.25};
    static const double Y[2] = {1.25, 0.75};
    // By kind (grids, adaptive ones, smooth grid) and ray: z of the hit and its normal
    static const double EXPECTED[3][2][4] = {
        {{0.09876543209876498, 0.028108484905129717, -0.00891244643333379, 0.999565146138515},
         {0.05658436213991802, -0.10858084446000142, -0.1823085783525949, 0.9772276001400129}},
        {{0.1494140625, 0.04767039923172253, -0.13656925185304294, 0.9894828813503488},
         {-0.017578125, 0.2371667184761763, -0.1572789817263064, 0.9586528409984388}},
        {{0.09876543209876498, -0.3978939272363785, -0.913549293826952, 0.08430961046457812},
         {0.05658436213991802, 0.46756693874600924, 0.7245252771237407, 0.5064032786233245}}};
    static const int KINDS[5] = {0, 0, 1, 1, 2};
    Vector3Dd net[4][4];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) net[i][j] = Vector3Dd(i, j, HEIGHTS[i][j]);
    }

    for (int k = 0; k < 5; k++) {
        const int steps = KINDS[k] == 1 ? 2 : 3;
        const SubdividedBezierPatch patch(ALL_SUBDIVISIONS[k], steps, steps, 0.0625, net);
        for (int r = 0; r < 2; r++) {
            SCOPED_TRACE(10*k + r);
            double depths[2];
            Vector3Dd points[2];
            Vector3Dd normals[2];

            // Action
            const int count = patch.intersect(Vector3Dd(X[r], Y[r], 4), Vector3Dd(0, 0, -1),
                SubdividedBezierPatch::POVRAY_MINIMUM_DEPTH, 0, 2, depths, points, normals);

            // Assert
            const double* expected = EXPECTED[KINDS[k]][r];
            ASSERT_EQ(1, count);
            EXPECT_EQ(expected[0], points[0].z());
            EXPECT_EQ(expected[1], normals[0].x());
            EXPECT_EQ(expected[2], normals[0].y());
            EXPECT_EQ(expected[3], normals[0].z());
        }
    }
}
