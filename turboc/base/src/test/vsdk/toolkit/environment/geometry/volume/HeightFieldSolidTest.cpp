#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <math.h>

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldTestFactory.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldTraceResult.h"

TEST(HeightFieldSolidTest, PlaneFieldHasExactCrossingsNormalAndContainment) {
    // 1. Arrange
    const HeightFieldSolid solid = HeightFieldTestFactory::createPlane();
    ASSERT_TRUE(solid.isValid());
    const Ray ray = Ray::fromAffine(Vector3Dd(1.3, 10, 2.6), Vector3Dd(0, -1, 0));
    RaySolidClassification classification;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);

    // Action
    const RaySolidQueryStatus::Value classified = solid.classifyRay(ray, RayCrossingQuery(0, Double::POSITIVE_INFINITY), classification);
    const RayFirstHitStatus::Value firstHit = solid.queryFirstHit(ray, RayCrossingQuery(0, Double::POSITIVE_INFINITY), &hit);

    // Assert
    ASSERT_EQ(classified, RaySolidQueryStatus::Supported);
    ASSERT_EQ(classification.boundaries.size(), 2);
    EXPECT_NEAR(classification.boundaries.get(0).t, 10 - 2.3, 1e-12);
    EXPECT_EQ(classification.boundaries.get(0).surfaceIndex, 0);
    EXPECT_NEAR(classification.boundaries.get(1).t, 10, 1e-12);
    EXPECT_EQ(classification.boundaries.get(1).surfaceIndex, 3);
    ASSERT_EQ(classification.insideSegments.size(), 3);
    EXPECT_FALSE(classification.insideSegments.get(0));
    EXPECT_TRUE(classification.insideSegments.get(1));
    EXPECT_FALSE(classification.insideSegments.get(2));

    ASSERT_EQ(firstHit, RayFirstHitStatus::Hit);
    const double length = sqrt(0.25 + 1 + 0.0625);
    EXPECT_NEAR(hit.normal.x(), -0.5/length, 1e-12);
    EXPECT_NEAR(hit.normal.y(), 1/length, 1e-12);
    EXPECT_NEAR(hit.normal.z(), -0.25/length, 1e-12);

    // Action
    // The PovRay traversal agrees on a slanted ray.
    const Ray slanted = Ray::fromAffine(Vector3Dd(1.3, 10, 2.6), Vector3Dd(0.1, -1, -0.05));
    const RaySolidQueryStatus::Value slantedClassified = solid.classifyRay(slanted, RayCrossingQuery(0, Double::POSITIVE_INFINITY), classification);
    double depth = 0;
    const HeightFieldTraceResult::Value traced = solid.traceFirstHit(Vector3Dd(1.3, 10, 2.6), Vector3Dd(0.1, -1, -0.05), depth);

    // Assert
    ASSERT_EQ(slantedClassified, RaySolidQueryStatus::Supported);
    ASSERT_FALSE(classification.boundaries.isEmpty());
    ASSERT_EQ(traced, HeightFieldTraceResult::Hit);
    EXPECT_NEAR(depth, classification.boundaries.get(0).t, 1e-9);

    // Action
    const HeightFieldTraceResult::Value tracedUpwards = solid.traceFirstHit(Vector3Dd(1.3, 10, 2.6), Vector3Dd(0, 1, 0), depth);
    const GeometryContainment::Value inside = solid.classifyPoint(Vector3Dd(1.3, 1, 2.6), 0);
    const GeometryContainment::Value outside = solid.classifyPoint(Vector3Dd(1.3, 3, 2.6), 0);
    const GeometryContainment::Value certifiedInside = solid.classifyPointCertified(Vector3Dd(1.3, 1, 2.6), 1e-6);
    const GeometryContainment::Value certifiedOutside = solid.classifyPointCertified(Vector3Dd(1.3, 3.9, 2.6), 1e-6);
    const GeometryContainment::Value certifiedBoundary = solid.classifyPointCertified(Vector3Dd(1.3, 2.3, 2.6), 1e-6);
    const GeometryContainment::Value beside = solid.classifyPoint(Vector3Dd(3.5, 1, 2), 0);

    // Assert
    EXPECT_EQ(tracedUpwards, HeightFieldTraceResult::MissedBounds);

    EXPECT_EQ(inside, GeometryContainment::Inside);
    EXPECT_EQ(outside, GeometryContainment::Outside);
    EXPECT_EQ(certifiedInside, GeometryContainment::Inside);
    EXPECT_EQ(certifiedOutside, GeometryContainment::Outside);
    EXPECT_EQ(certifiedBoundary, GeometryContainment::Boundary);
    EXPECT_EQ(beside, GeometryContainment::Outside);

    // Action
    GeometryBounds bounds;
    solid.getBounds(bounds);

    // Assert
    ASSERT_EQ(bounds.getKind(), GeometryBounds::Kind::Finite);
    EXPECT_DOUBLE_EQ(bounds.getMaximum().y(), 1 + 1.5 + 0.75);
}

TEST(HeightFieldSolidTest, TraversalAndExactClassificationAgreeOnHills) {
    // 1. Arrange
    const HeightFieldSolid solid = HeightFieldTestFactory::createHills();
    long compared = 0;
    for (int i = 0; i < 400; ++i) {
        const Vector3Dd origin(-3 + 0.055*i, 9, 1.013 + 0.037*i);
        const Vector3Dd direction(cos(0.3*i), -1.1 - 0.4*sin(0.7*i), sin(0.3*i));
        const Ray ray = Ray::fromAffine(origin, direction);

        // Action / Assert
        RaySolidClassification classification;
        ASSERT_EQ(solid.classifyRay(ray, RayCrossingQuery(0, Double::POSITIVE_INFINITY), classification),
            RaySolidQueryStatus::Supported);
        // Membership between boundaries matches point containment.
        for (long k = 0; k + 1 < classification.boundaries.size(); ++k) {
            const double t = 0.5*(classification.boundaries.get(k).t + classification.boundaries.get(k + 1).t);
            const GeometryContainment::Value c = solid.classifyPoint(origin.add(direction.multiply(t)), 0);
            EXPECT_EQ(c == GeometryContainment::Inside, (BOOLEAN)classification.insideSegments.get(k + 1));
        }
        double depth = 0;
        if (solid.traceFirstHit(origin, direction, depth) != HeightFieldTraceResult::Hit) continue;
        // The PovRay traversal may report hits on cells just outside the box.
        const Vector3Dd p = origin.add(direction.multiply(depth));
        if (p.x() < 1 || p.x() > 15 || p.z() < 1 || p.z() > 15) continue;
        ASSERT_FALSE(classification.boundaries.isEmpty());
        const RayBoundary& first = classification.boundaries.get(0);
        if (first.surfaceIndex != 0) continue;
        EXPECT_NEAR(depth, first.t, 1e-6*(1 + first.t));
        ++compared;
    }

    // Assert
    EXPECT_GT(compared, 150);
}

TEST(HeightFieldSolidTest, CertifiedBoxesAndInvalidGrids) {
    // 1. Arrange
    const HeightFieldSolid solid = HeightFieldTestFactory::createPlane();
    HeightFieldSolid outside(3, 3, Vector3Dd(0, 0, 0), Vector3Dd(4, 1, 2));
    RaySolidClassification classification;

    // Action
    const GeometryContainment::Value insideBox = solid.classifyBoxCertified(Vector3Dd(2, 0.5, 2), Vector3Dd(0.4, 0.2, 0.4));
    const GeometryContainment::Value outsideBox = solid.classifyBoxCertified(Vector3Dd(2, 4.6, 2), Vector3Dd(0.4, 0.2, 0.4));
    const GeometryContainment::Value crossedBox = solid.classifyBoxCertified(Vector3Dd(2, 2.5, 2), Vector3Dd(0.4, 0.5, 0.4));
    const RaySolidQueryStatus::Value outsideStatus = outside.classifyRay(Ray::fromAffine(Vector3Dd(1, 5, 1), Vector3Dd(0, -1, 0)),
        RayCrossingQuery(0, Double::POSITIVE_INFINITY), classification);

    // Assert
    EXPECT_EQ(insideBox, GeometryContainment::Inside);
    EXPECT_EQ(outsideBox, GeometryContainment::Outside);
    EXPECT_EQ(crossedBox, GeometryContainment::Indeterminate);
    EXPECT_FALSE(outside.isValid());
    EXPECT_EQ(outsideStatus, RaySolidQueryStatus::Indeterminate);
}

VITRAL_TEST_MAIN()
