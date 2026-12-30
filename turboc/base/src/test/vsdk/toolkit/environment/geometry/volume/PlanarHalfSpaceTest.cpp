#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingKind.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RayInstanceStep.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(PlanarHalfSpaceTest, ReflectedInstanceKeepsBoundaryAndInterior) {
    // 1. Arrange
    PlanarHalfSpace half(1,0,0,-1);
    SimpleBody body;
    body.setGeometryReference(&half);
    body.setScale(Vector3Dd(-2,3,1));
    const Ray ray = Ray::fromAffine(Vector3Dd(-4,0,0), Vector3Dd(1,0,0));
    GeometryQueryWorkspace workspace;

    // Action
    const RaySolidQueryStatus::Value classified = body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, classified);
    ASSERT_EQ(1, workspace.solidResult().getBoundaries().size());
    EXPECT_DOUBLE_EQ(2, workspace.solidResult().getBoundaries().get(0).getT());
    EXPECT_EQ(&half, workspace.solidResult().getBoundaries().get(0).getGeometry());
    ASSERT_EQ(2, workspace.solidResult().getInsideSegments().size());
    EXPECT_FALSE(workspace.solidResult().getInsideSegments().get(0));
    EXPECT_TRUE(workspace.solidResult().getInsideSegments().get(1));
    RayInstanceStep step;
    ASSERT_TRUE(workspace.solidResult().getBoundaries().get(0).getInstance(0, step));
    EXPECT_EQ(&body, step.getInstance());
}

TEST(PlanarHalfSpaceTest, DeferredDetailPreservesLeafAndOrientation) {
    // 1. Arrange
    PlanarHalfSpace solid(2,0,0,-4);
    const Ray ray=Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0));
    RayBoundary boundary;

    // Action
    const RayFirstHitStatus::Value firstHit = solid.queryFirstHit(ray,RayCrossingQuery(0,10),NULL,&boundary);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit,firstHit);
    EXPECT_EQ(&solid,boundary.getGeometry());
    EXPECT_DOUBLE_EQ(5,boundary.getT());

    // Action
    boundary.setNormalReversed(TRUE);
    RayHit detail(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL,FALSE);
    const RayFirstHitStatus::Value detailStatus = solid.querySurfaceDetail(ray,boundary,&detail);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit,detailStatus);
    EXPECT_DOUBLE_EQ(2,detail.getPoint().x());
    EXPECT_DOUBLE_EQ(-1,detail.getNormal().x());
}

TEST(PlanarHalfSpaceTest, ContainmentBoundsAndIndependentCopy) {
    // 1. Arrange
    PlanarHalfSpace half(2,0,0,-2);
    PlanarHalfSpace invalid(0,0,0,1);
    PlanarHalfSpace tiny(1e-200,0,0,0);
    PlanarHalfSpace shallow(1e-100,0,0,0);

    // Action
    const GeometryContainment::Value inside = half.classifyPoint(Vector3Dd(0,0,0), 0);
    const GeometryContainment::Value boundary = half.classifyPoint(Vector3Dd(1,0,0), 0);
    const GeometryContainment::Value boundaryWithinTolerance = half.classifyPoint(Vector3Dd(1.05,0,0), 0.1);
    const GeometryContainment::Value outside = half.classifyPoint(Vector3Dd(1.2,0,0), 0.1);
    const GeometryContainment::Value negativeTolerance = half.classifyPoint(Vector3Dd(), -1);
    const GeometryContainment::Value invalidPlane = invalid.classifyPoint(Vector3Dd(), 0);
    const GeometryContainment::Value tinyPlane = tiny.classifyPoint(Vector3Dd(), 0);
    const GeometryContainment::Value shallowPlane = shallow.classifyPoint(Vector3Dd(1e-250,0,0), 0);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, inside);
    EXPECT_EQ(GeometryContainment::Boundary, boundary);
    EXPECT_EQ(GeometryContainment::Boundary, boundaryWithinTolerance);
    EXPECT_EQ(GeometryContainment::Outside, outside);
    EXPECT_EQ(GeometryContainment::InvalidInput, negativeTolerance);
    EXPECT_EQ(GeometryContainment::InvalidInput, invalidPlane);
    EXPECT_EQ(GeometryContainment::Indeterminate, tinyPlane);
    EXPECT_EQ(GeometryContainment::Indeterminate, shallowPlane);

    // Action
    GeometryBounds bounds;
    half.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Unbounded, bounds.getKind());

    // Action
    Geometry* copy = half.copyGeometry();
    const GeometryContainment::Value copiedInside = copy->classifyPoint(Vector3Dd(), 0);

    // Assert
    ASSERT_NE(NULL, copy);
    EXPECT_EQ(GeometryContainment::Inside, copiedInside);
    delete copy;
}

TEST(PlanarHalfSpaceTest, OrderedCrossingAndEndpointStates) {
    // 1. Arrange
    PlanarHalfSpace half(2,0,0,-2);
    const Ray leaving = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    RayCrossingTestCollector crossings;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);
    RayBoundary boundary;
    RaySolidClassification solid;
    const Ray entering = Ray::fromAffine(Vector3Dd(3,0,0), Vector3Dd(-2,0,0));
    RayCrossingTestCollector opposite;

    // Action
    const RayCrossingSupport::Value leavingSupport = half.emitRayCrossings(leaving, RayCrossingQuery(0,4), crossings);
    const RayFirstHitStatus::Value firstHit = half.queryFirstHit(leaving, RayCrossingQuery(2,2), &hit, &boundary);
    const RaySolidQueryStatus::Value leavingStatus = half.classifyRay(leaving, RayCrossingQuery(2,4), solid);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, leavingSupport);
    ASSERT_EQ(1, crossings.roots.size());
    EXPECT_DOUBLE_EQ(2, crossings.roots.get(0));
    EXPECT_EQ(RayCrossingKind::Leaving, crossings.kinds.get(0));
    EXPECT_EQ(&half, crossings.geometries.get(0));
    ASSERT_EQ(RayFirstHitStatus::Hit, firstHit);
    EXPECT_EQ(&half, boundary.getGeometry());
    EXPECT_DOUBLE_EQ(1, hit.getPoint().x());
    EXPECT_DOUBLE_EQ(1, hit.getNormal().x());
    ASSERT_EQ(RaySolidQueryStatus::Supported, leavingStatus);
    ASSERT_EQ(1, solid.getBoundaries().size());
    ASSERT_EQ(2, solid.getInsideSegments().size());
    EXPECT_TRUE(solid.getInsideSegments().get(0));
    EXPECT_FALSE(solid.getInsideSegments().get(1));

    // Action
    const RayCrossingSupport::Value enteringSupport = half.emitRayCrossings(entering, RayCrossingQuery(0,4), opposite);
    const RaySolidQueryStatus::Value enteringStatus = half.classifyRay(entering, RayCrossingQuery(1,4), solid);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, enteringSupport);
    ASSERT_EQ(1, opposite.roots.size());
    EXPECT_DOUBLE_EQ(1, opposite.roots.get(0));
    EXPECT_EQ(RayCrossingKind::Entering, opposite.kinds.get(0));
    ASSERT_EQ(RaySolidQueryStatus::Supported, enteringStatus);
    ASSERT_EQ(2, solid.getInsideSegments().size());
    EXPECT_FALSE(solid.getInsideSegments().get(0));
    EXPECT_TRUE(solid.getInsideSegments().get(1));
}

TEST(PlanarHalfSpaceTest, ParallelAndClippedIntervalsRemainDistinct) {
    // 1. Arrange
    PlanarHalfSpace half(1,0,0,0);
    RaySolidClassification solid;

    // Action
    const RaySolidQueryStatus::Value insideParallel = half.classifyRay(
        Ray::fromAffine(Vector3Dd(-1,0,0), Vector3Dd(0,1,0)), RayCrossingQuery(0,4), solid);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, insideParallel);
    ASSERT_EQ(1, solid.getInsideSegments().size());
    EXPECT_TRUE(solid.getInsideSegments().get(0));

    // Action
    const RaySolidQueryStatus::Value outsideParallel = half.classifyRay(
        Ray::fromAffine(Vector3Dd(1,0,0), Vector3Dd(0,1,0)), RayCrossingQuery(0,4), solid);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, outsideParallel);
    ASSERT_EQ(1, solid.getInsideSegments().size());
    EXPECT_FALSE(solid.getInsideSegments().get(0));

    // Action
    const RaySolidQueryStatus::Value coincident = half.classifyRay(
        Ray::fromAffine(Vector3Dd(), Vector3Dd(0,1,0)), RayCrossingQuery(0,4), solid);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, coincident);
    EXPECT_TRUE(solid.getInsideSegments().isEmpty());

    // Action
    const RaySolidQueryStatus::Value clipped = half.classifyRay(
        Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(1,0,0)), RayCrossingQuery(0,2), solid);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, clipped);
    ASSERT_EQ(1, solid.getInsideSegments().size());
    EXPECT_TRUE(solid.getInsideSegments().get(0));
    EXPECT_TRUE(solid.getBoundaries().isEmpty());
}

VITRAL_TEST_MAIN()
