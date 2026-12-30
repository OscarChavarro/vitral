#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingKind.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"

TEST(InfinitePlaneTest, SurfaceQueryPreservesAffineParameterAndDetail) {
    // 1. Arrange
    InfinitePlane plane(2,0,0,-2);
    const Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    RayCrossingTestCollector crossings;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);
    RayBoundary boundary;
    RaySolidClassification solid;

    // Action
    const RayCrossingSupport::Value support = plane.emitRayCrossings(ray, RayCrossingQuery(0,4), crossings);
    const RayFirstHitStatus::Value firstHit = plane.queryFirstHit(ray, RayCrossingQuery(2,2), &hit, &boundary);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, support);
    ASSERT_EQ(1, crossings.roots.size());
    EXPECT_DOUBLE_EQ(2, crossings.roots.get(0));
    EXPECT_EQ(RayCrossingKind::Unclassified, crossings.kinds.get(0));
    EXPECT_EQ(&plane, crossings.geometries.get(0));
    ASSERT_EQ(RayFirstHitStatus::Hit, firstHit);
    EXPECT_DOUBLE_EQ(2, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(1, hit.getPoint().x());
    EXPECT_DOUBLE_EQ(1, hit.getNormal().x());
    EXPECT_EQ(&plane, boundary.getGeometry());
    EXPECT_EQ(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, hit.getAvailableDetailMask());

    // Action
    const RayFirstHitStatus::Value clippedHit = plane.queryFirstHit(ray, RayCrossingQuery(0,1), &hit);
    const RaySolidQueryStatus::Value solidStatus = plane.classifyRay(ray, RayCrossingQuery(0,4), solid);
    const GeometryContainment::Value pointStatus = plane.classifyPoint(Vector3Dd(), 0);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Miss, clippedHit);
    EXPECT_FALSE(hit.hasHitDistance());
    EXPECT_EQ(RaySolidQueryStatus::Unsupported, solidStatus);
    EXPECT_EQ(GeometryContainment::Unsupported, pointStatus);
}

TEST(InfinitePlaneTest, ParallelCoincidentDegenerateAndBoundsAreExplicit) {
    // 1. Arrange
    InfinitePlane plane(1,0,0,0);
    RayCrossingTestCollector events;
    const Ray parallel = Ray::fromAffine(Vector3Dd(1,0,0), Vector3Dd(0,1,0));
    const Ray coincident = Ray::fromAffine(Vector3Dd(), Vector3Dd(0,1,0));
    InfinitePlane invalid(0,0,0,1);
    InfinitePlane tiny(1e-200,0,0,0);
    InfinitePlane shallow(1e-100,0,0,1);
    GeometryBounds bounds;

    // Action
    const RayCrossingSupport::Value parallelSupport = plane.emitRayCrossings(parallel, RayCrossingQuery(0,4), events);

    // Assert
    EXPECT_EQ(RayCrossingSupport::Supported, parallelSupport);
    EXPECT_TRUE(events.roots.isEmpty());

    // Action
    const RayCrossingSupport::Value coincidentSupport = plane.emitRayCrossings(coincident, RayCrossingQuery(0,4), events);
    const RayFirstHitStatus::Value invalidStatus = invalid.queryFirstHit(parallel, RayCrossingQuery(0,4), NULL);
    const RayFirstHitStatus::Value tinyStatus = tiny.queryFirstHit(parallel, RayCrossingQuery(0,4), NULL);
    const RayFirstHitStatus::Value shallowStatus = shallow.queryFirstHit(
        Ray::fromAffine(Vector3Dd(), Vector3Dd(1e-250,1,0)), RayCrossingQuery(0,4), NULL);

    // Assert
    EXPECT_EQ(RayCrossingSupport::Indeterminate, coincidentSupport);
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, invalidStatus);
    EXPECT_EQ(RayFirstHitStatus::Indeterminate, tinyStatus);
    EXPECT_EQ(RayFirstHitStatus::Indeterminate, shallowStatus);

    // Action
    plane.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Unbounded, bounds.getKind());

    // Action
    invalid.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, bounds.getKind());
}

TEST(InfinitePlaneTest, CopyIsIndependentOfTheOriginal) {
    // 1. Arrange
    InfinitePlane plane(1,0,0,0);
    Geometry* copy = plane.copyGeometry();
    ASSERT_NE(NULL, copy);

    // Action
    plane.setD(-5);
    const RayFirstHitStatus::Value copyStatus = copy->queryFirstHit(
        Ray::fromAffine(Vector3Dd(-2,0,0), Vector3Dd(1,0,0)), RayCrossingQuery(2,2), NULL);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Hit, copyStatus);
    delete copy;
}

TEST(InfinitePlaneTest, IntersectionDepthExcludesTheParallelTolerance) {
    // 1. Arrange
    double depth = 0;

    // Action
    const RayFirstHitStatus::Value belowTolerance = InfinitePlane::intersectionDepth(0.001, 0.0005, 0.001, 0, 10, FALSE, depth);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Miss, belowTolerance);

    // Action
    const RayFirstHitStatus::Value atTolerance = InfinitePlane::intersectionDepth(0.001, 0.001, 0.001, 0, 10, FALSE, depth);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, atTolerance);
    EXPECT_DOUBLE_EQ(1, depth);
}

VITRAL_TEST_MAIN()
