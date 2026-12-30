#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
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
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(QuadricSurfaceTest, EllipsoidAndParaboloidUseAffineRoots) {
    // 1. Arrange
    QuadricSurface ellipsoid(Vector3Dd(1,4,9), Vector3Dd(), Vector3Dd(), -1);
    const Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);
    RayBoundary boundary;
    RayCrossingTestCollector events;
    QuadricSurface paraboloid(Vector3Dd(1,1,0), Vector3Dd(), Vector3Dd(0,0,-1), 0);
    const Ray vertical=Ray::fromAffine(Vector3Dd(1,0,3), Vector3Dd(0,0,-2));
    RayCrossingTestCollector verticalEvents;
    QuadricSurface plane(Vector3Dd(0,0,0), Vector3Dd(), Vector3Dd(0,0,1), 0);

    // Action
    const RayFirstHitStatus::Value firstHit = ellipsoid.queryFirstHit(ray, RayCrossingQuery(0,10), &hit, &boundary);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, firstHit);
    EXPECT_DOUBLE_EQ(1, boundary.getT());
    EXPECT_EQ(&ellipsoid, boundary.getGeometry());
    EXPECT_DOUBLE_EQ(-1, hit.getPoint().x());
    EXPECT_DOUBLE_EQ(-1, hit.getNormal().x());

    // Action
    RayHit deferred(RayHit::DETAIL_NORMAL, FALSE);
    boundary.setNormalReversed(TRUE);
    const RayFirstHitStatus::Value detailStatus = ellipsoid.querySurfaceDetail(ray, boundary, &deferred);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, detailStatus);
    EXPECT_DOUBLE_EQ(1, deferred.getNormal().x());

    // Action
    const RayCrossingSupport::Value support = ellipsoid.emitRayCrossings(ray, RayCrossingQuery(0,10), events);
    const GeometryContainment::Value center = ellipsoid.classifyPoint(Vector3Dd(),0);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, support);
    ASSERT_EQ(2, events.roots.size());
    EXPECT_DOUBLE_EQ(1, events.roots.get(0));
    EXPECT_DOUBLE_EQ(2, events.roots.get(1));
    EXPECT_EQ(GeometryContainment::Inside, center);

    // Action
    const RayFirstHitStatus::Value verticalHit = paraboloid.queryFirstHit(vertical,RayCrossingQuery(0,10),&hit,&boundary);
    const RayCrossingSupport::Value verticalSupport = paraboloid.emitRayCrossings(vertical, RayCrossingQuery(0,10), verticalEvents);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, verticalHit);
    EXPECT_DOUBLE_EQ(1, boundary.getT());
    ASSERT_EQ(RayCrossingSupport::Supported, verticalSupport);
    ASSERT_EQ(1, verticalEvents.roots.size());
    EXPECT_EQ(RayCrossingKind::Leaving, verticalEvents.kinds.get(0));

    // Action
    const RayFirstHitStatus::Value withinThePlane = plane.queryFirstHit(
        Ray::fromAffine(Vector3Dd(),Vector3Dd(1,0,0)), RayCrossingQuery(0,10), &hit, &boundary);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Indeterminate, withinThePlane);
}

TEST(QuadricSurfaceTest, SolidIntervalsHandleEllipsoidsComplementsAndClipping) {
    // 1. Arrange
    QuadricSurface solid(Vector3Dd(1,1,1), Vector3Dd(), Vector3Dd(), -1);
    QuadricSurface complement(Vector3Dd(-1,-1,-1), Vector3Dd(), Vector3Dd(), 1);
    const Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0));
    RaySolidClassification result;

    // Action
    const RaySolidQueryStatus::Value solidStatus = solid.classifyRay(ray,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, solidStatus);
    ASSERT_EQ(2, result.getBoundaries().size());
    ASSERT_EQ(3, result.getInsideSegments().size());
    EXPECT_DOUBLE_EQ(2, result.getBoundaries().get(0).getT());
    EXPECT_DOUBLE_EQ(4, result.getBoundaries().get(1).getT());
    EXPECT_EQ(&solid, result.getBoundaries().get(0).getGeometry());
    EXPECT_FALSE(result.getInsideSegments().get(0));
    EXPECT_TRUE(result.getInsideSegments().get(1));
    EXPECT_FALSE(result.getInsideSegments().get(2));

    // Action
    const RaySolidQueryStatus::Value complementStatus = complement.classifyRay(ray,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, complementStatus);
    ASSERT_EQ(3, result.getInsideSegments().size());
    EXPECT_TRUE(result.getInsideSegments().get(0));
    EXPECT_FALSE(result.getInsideSegments().get(1));
    EXPECT_TRUE(result.getInsideSegments().get(2));

    // Action
    const RaySolidQueryStatus::Value innerStatus = solid.classifyRay(ray,RayCrossingQuery(2.5,3.5),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, innerStatus);
    EXPECT_EQ(0, result.getBoundaries().size());
    ASSERT_EQ(1, result.getInsideSegments().size());
    EXPECT_TRUE(result.getInsideSegments().get(0));

    // Action
    const RaySolidQueryStatus::Value endpointStatus = solid.classifyRay(ray,RayCrossingQuery(2,4),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, endpointStatus);
    ASSERT_EQ(3, result.getInsideSegments().size());
    EXPECT_FALSE(result.getInsideSegments().get(0));
    EXPECT_TRUE(result.getInsideSegments().get(1));
    EXPECT_FALSE(result.getInsideSegments().get(2));
}

TEST(QuadricSurfaceTest, SolidIntervalsHandleLinearTangencyAndCoincidence) {
    // 1. Arrange
    QuadricSurface paraboloid(Vector3Dd(1,1,0), Vector3Dd(), Vector3Dd(0,0,-1), 0);
    RaySolidClassification result;
    const Ray vertical=Ray::fromAffine(Vector3Dd(1,0,3),Vector3Dd(0,0,-2));
    QuadricSurface sphere(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1);
    QuadricSurface inverse(Vector3Dd(-1,-1,-1),Vector3Dd(),Vector3Dd(),1);
    const Ray tangent=Ray::fromAffine(Vector3Dd(-3,1,0),Vector3Dd(1,0,0));
    QuadricSurface plane(Vector3Dd(0,0,0),Vector3Dd(),Vector3Dd(0,0,1),0);

    // Action
    const RaySolidQueryStatus::Value verticalStatus = paraboloid.classifyRay(vertical,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, verticalStatus);
    ASSERT_EQ(1, result.getBoundaries().size());
    ASSERT_EQ(2, result.getInsideSegments().size());
    EXPECT_DOUBLE_EQ(1, result.getBoundaries().get(0).getT());
    EXPECT_TRUE(result.getInsideSegments().get(0));
    EXPECT_FALSE(result.getInsideSegments().get(1));

    // Action
    const RaySolidQueryStatus::Value tangentStatus = sphere.classifyRay(tangent,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, tangentStatus);
    EXPECT_EQ(0, result.getBoundaries().size());
    ASSERT_EQ(1, result.getInsideSegments().size());
    EXPECT_FALSE(result.getInsideSegments().get(0));

    // Action
    const RaySolidQueryStatus::Value inverseStatus = inverse.classifyRay(tangent,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, inverseStatus);
    ASSERT_EQ(1, result.getInsideSegments().size());
    EXPECT_TRUE(result.getInsideSegments().get(0));

    // Action
    const RaySolidQueryStatus::Value withinThePlane = plane.classifyRay(
        Ray::fromAffine(Vector3Dd(),Vector3Dd(1,0,0)),RayCrossingQuery(0,10),result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, withinThePlane);
    EXPECT_EQ(0, result.getInsideSegments().size());
    EXPECT_EQ(0, result.getBoundaries().size());
}

TEST(QuadricSurfaceTest, SolidIntervalsPreserveAffineInstanceProvenance) {
    // 1. Arrange
    SimpleBody body;
    QuadricSurface* quadric = new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1);
    body.setGeometry(quadric);
    body.setPosition(Vector3Dd(3,0,0));
    body.setScale(Vector3Dd(2,1,1));
    const Ray ray = Ray::fromAffine(Vector3Dd(-1,0,0),Vector3Dd(2,0,0));
    RaySolidClassification result;

    // Action
    const RaySolidQueryStatus::Value status = body.classifyRay(ray,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status);
    ASSERT_EQ(2, result.getBoundaries().size());
    EXPECT_DOUBLE_EQ(1, result.getBoundaries().get(0).getT());
    EXPECT_DOUBLE_EQ(3, result.getBoundaries().get(1).getT());
    EXPECT_EQ(quadric, result.getBoundaries().get(0).getGeometry());
    EXPECT_EQ(1, result.getBoundaries().get(0).getInstanceCount());
}

TEST(QuadricSurfaceTest, FiniteBoundsEncloseShiftedMixedEllipsoid) {
    // 1. Arrange
    QuadricSurface quadric(Vector3Dd(2,2,4),Vector3Dd(2,0,0),Vector3Dd(0,6,-4),-2);
    GeometryBounds bounds;
    SimpleBody body;
    body.setGeometryReference(&quadric);
    body.setPosition(Vector3Dd(4,0,0));
    body.setScale(Vector3Dd(-2,1,1));

    // Action
    quadric.getBounds(bounds);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    const double extent=Math::sqrt(6.0);
    EXPECT_NEAR(1-extent,bounds.getMinimum().x(),1e-12);
    EXPECT_NEAR(1+extent,bounds.getMaximum().x(),1e-12);
    EXPECT_NEAR(-2-extent,bounds.getMinimum().y(),1e-12);
    EXPECT_NEAR(-2+extent,bounds.getMaximum().y(),1e-12);
    EXPECT_NEAR(-1,bounds.getMinimum().z(),1e-12);
    EXPECT_NEAR(2,bounds.getMaximum().z(),1e-12);

    // Action
    double* legacy=quadric.getMinMax();

    // Assert
    EXPECT_DOUBLE_EQ(bounds.getMinimum().x(),legacy[0]);
    EXPECT_DOUBLE_EQ(bounds.getMaximum().z(),legacy[5]);
    delete[] legacy;

    // Action
    body.getWorldBounds(bounds);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite,bounds.getKind());
    EXPECT_NEAR(2-2*extent,bounds.getMinimum().x(),1e-11);
    EXPECT_NEAR(2+2*extent,bounds.getMaximum().x(),1e-11);
}

TEST(QuadricSurfaceTest, BoundsAreConservativeForUnboundedAndInvalidInputs) {
    // 1. Arrange
    GeometryBounds bounds;
    QuadricSurface inverse(Vector3Dd(-1,-1,-1),Vector3Dd(),Vector3Dd(),1);
    QuadricSurface cylinder(Vector3Dd(1,1,0),Vector3Dd(),Vector3Dd(),-1);
    QuadricSurface tiny(Vector3Dd(1e-15,1,1),Vector3Dd(),Vector3Dd(),-1);
    QuadricSurface invalid(Vector3Dd(Double::POSITIVE_INFINITY,1,1),Vector3Dd(),Vector3Dd(),-1);
    QuadricSurface overflow(Vector3Dd(1e200,1e200,1e200),Vector3Dd(),Vector3Dd(),-1);

    // Action
    inverse.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Unbounded,bounds.getKind());

    // Action
    cylinder.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Unbounded,bounds.getKind());

    // Action
    tiny.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Unbounded,bounds.getKind());

    // Action
    invalid.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate,bounds.getKind());

    // Action
    overflow.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate,bounds.getKind());
}

TEST(QuadricSurfaceTest, MixedTermSolidIntervalsAgreeWithAnalyticRoots) {
    // 1. Arrange
    QuadricSurface quadric(Vector3Dd(2,2,4),Vector3Dd(2,0,0),Vector3Dd(0,6,-4),-2);
    const Ray ray=Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0));
    RaySolidClassification result;

    // Action
    const RaySolidQueryStatus::Value status = quadric.classifyRay(ray,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported,status);
    ASSERT_EQ(2,result.getBoundaries().size());
    ASSERT_EQ(3,result.getInsideSegments().size());
    EXPECT_DOUBLE_EQ(2,result.getBoundaries().get(0).getT());
    EXPECT_DOUBLE_EQ(4,result.getBoundaries().get(1).getT());
    EXPECT_FALSE(result.getInsideSegments().get(0));
    EXPECT_TRUE(result.getInsideSegments().get(1));
    EXPECT_FALSE(result.getInsideSegments().get(2));
}

VITRAL_TEST_MAIN()
