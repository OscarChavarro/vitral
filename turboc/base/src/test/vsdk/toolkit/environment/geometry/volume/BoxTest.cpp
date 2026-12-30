#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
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
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(BoxTest, InstancePreservesAffineParameterAndProvenance) {
    // 1. Arrange
    Box box(2,2,2);
    SimpleBody body;
    body.setGeometryReference(&box);
    body.setPosition(Vector3Dd(10,0,0));
    body.setScale(Vector3Dd(-2,3,1));
    const Ray ray = Ray::fromAffine(Vector3Dd(4,0,0), Vector3Dd(2,0,0));
    GeometryQueryWorkspace workspace;

    // Action
    const RaySolidQueryStatus::Value status = body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());
    const GeometryContainment::Value inside = body.classifyPoint(Vector3Dd(10,0,0), 0.1);
    const GeometryContainment::Value nearTheXFace = body.classifyPoint(Vector3Dd(12.05,0,0), 0.1);
    const GeometryContainment::Value nearTheYFace = body.classifyPoint(Vector3Dd(10,2.95,0), 0.1);
    const GeometryContainment::Value outside = body.classifyPoint(Vector3Dd(7.8,0,0), 0.1);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status);
    ASSERT_EQ(2, workspace.solidResult().getBoundaries().size());
    EXPECT_DOUBLE_EQ(2, workspace.solidResult().getBoundaries().get(0).getT());
    EXPECT_DOUBLE_EQ(4, workspace.solidResult().getBoundaries().get(1).getT());
    EXPECT_EQ(&box, workspace.solidResult().getBoundaries().get(0).getGeometry());
    RayInstanceStep step;
    ASSERT_TRUE(workspace.solidResult().getBoundaries().get(0).getInstance(0, step));
    EXPECT_EQ(&body, step.getInstance());
    // Certified under the reflected nonuniform placement: world x in [8,12],
    // y in [-3,3], z in [-1,1].
    EXPECT_EQ(GeometryContainment::Inside, inside);
    EXPECT_EQ(GeometryContainment::Boundary, nearTheXFace);
    EXPECT_EQ(GeometryContainment::Boundary, nearTheYFace);
    EXPECT_EQ(GeometryContainment::Outside, outside);
}

TEST(BoxTest, ArbitraryBoundsSupportSharedSolidQueriesAndDeferredDetail) {
    // 1. Arrange
    Box box(Vector3Dd(-2,-1,-3),Vector3Dd(4,3,1));
    const Ray ray=Ray::fromAffine(Vector3Dd(-4,0,0),Vector3Dd(1,0,0));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);
    RayBoundary boundary;

    // Action
    const RayFirstHitStatus::Value firstHit = box.queryFirstHit(ray,RayCrossingQuery(0,10),&hit,&boundary);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit,firstHit);
    EXPECT_DOUBLE_EQ(2,boundary.getT());
    EXPECT_EQ(&box,boundary.getGeometry());
    EXPECT_DOUBLE_EQ(-2,hit.getPoint().x());
    EXPECT_DOUBLE_EQ(-1,hit.getNormal().x());

    // Action
    boundary.setNormalReversed(TRUE);
    RayHit deferred(RayHit::DETAIL_NORMAL,FALSE);
    const RayFirstHitStatus::Value detailStatus = box.querySurfaceDetail(ray,boundary,&deferred);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit,detailStatus);
    EXPECT_DOUBLE_EQ(1,deferred.getNormal().x());

    // Action
    RaySolidClassification result;
    const RaySolidQueryStatus::Value solidStatus = box.classifyRay(ray,RayCrossingQuery(0,10),result);
    const GeometryContainment::Value center = box.classifyPoint(Vector3Dd(0,0,0),0);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported,solidStatus);
    ASSERT_EQ(2,result.getBoundaries().size());
    ASSERT_EQ(3,result.getInsideSegments().size());
    EXPECT_DOUBLE_EQ(2,result.getBoundaries().get(0).getT());
    EXPECT_DOUBLE_EQ(8,result.getBoundaries().get(1).getT());
    EXPECT_FALSE(result.getInsideSegments().get(0));
    EXPECT_TRUE(result.getInsideSegments().get(1));
    EXPECT_FALSE(result.getInsideSegments().get(2));
    EXPECT_EQ(GeometryContainment::Inside,center);

    // Action
    const BOOLEAN found = box.doIntersectionFirstHit(ray,&hit);

    // Assert
    ASSERT_TRUE(found);
    EXPECT_DOUBLE_EQ(-2,hit.getPoint().x());

    // Action
    Geometry* clone=box.copyGeometry();

    // Assert
    ASSERT_NE(NULL,clone);

    // Action
    GeometryBounds copied;
    clone->getBounds(copied);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite,copied.getKind());
    EXPECT_DOUBLE_EQ(-2,copied.getMinimum().x());
    EXPECT_DOUBLE_EQ(4,copied.getMaximum().x());
    delete clone;

    // Action
    box.getRawBounds()[0]=Vector3Dd(-1,-1,-3);
    const RayFirstHitStatus::Value firstHitAfterEdit = box.queryFirstHit(ray,RayCrossingQuery(0,10),NULL,&boundary);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit,firstHitAfterEdit);
    EXPECT_DOUBLE_EQ(3,boundary.getT());
}

TEST(BoxTest, FirstHitCrossingsAndClippedSolidShareAffineParameters) {
    // 1. Arrange
    Box box(2,2,2);
    const Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    RayCrossingTestCollector hits;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);
    RayBoundary boundary;
    RaySolidClassification solid;

    // Action
    const RayCrossingSupport::Value support = box.emitRayCrossings(ray, RayCrossingQuery(0,4), hits);
    const RayFirstHitStatus::Value firstHit = box.queryFirstHit(ray, RayCrossingQuery(0,4), &hit, &boundary);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, support);
    ASSERT_EQ(2, hits.roots.size());
    EXPECT_DOUBLE_EQ(1, hits.roots.get(0));
    EXPECT_DOUBLE_EQ(2, hits.roots.get(1));
    EXPECT_EQ(RayCrossingKind::Entering, hits.kinds.get(0));
    EXPECT_EQ(RayCrossingKind::Leaving, hits.kinds.get(1));
    ASSERT_EQ(RayFirstHitStatus::Hit, firstHit);
    EXPECT_DOUBLE_EQ(1, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(-1, hit.getPoint().x());
    EXPECT_DOUBLE_EQ(-1, hit.getNormal().x());
    EXPECT_EQ(&box, boundary.getGeometry());
    EXPECT_TRUE(hit.isDetailAvailabilityKnown());
    EXPECT_EQ(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, hit.getAvailableDetailMask());

    // Action
    const RayFirstHitStatus::Value clippedHit = box.queryFirstHit(ray, RayCrossingQuery(1.1,1.9), &hit);
    const RaySolidQueryStatus::Value clippedStatus = box.classifyRay(ray, RayCrossingQuery(1.1,1.9), solid);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Miss, clippedHit);
    ASSERT_EQ(RaySolidQueryStatus::Supported, clippedStatus);
    ASSERT_EQ(1, solid.getInsideSegments().size());
    EXPECT_TRUE(solid.getInsideSegments().get(0));
    EXPECT_TRUE(solid.getBoundaries().isEmpty());

    // Action
    const RaySolidQueryStatus::Value endpointStatus = box.classifyRay(ray, RayCrossingQuery(1,2), solid);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, endpointStatus);
    ASSERT_EQ(2, solid.getBoundaries().size());
    ASSERT_EQ(3, solid.getInsideSegments().size());
    EXPECT_FALSE(solid.getInsideSegments().get(0));
    EXPECT_TRUE(solid.getInsideSegments().get(1));
    EXPECT_FALSE(solid.getInsideSegments().get(2));
}

TEST(BoxTest, TangencyOverlapAndNumericalFailuresAreExplicit) {
    // 1. Arrange
    Box box(2,2,2);
    RayCrossingTestCollector tangent;
    const Ray corner = Ray::fromAffine(Vector3Dd(-2,0,0), Vector3Dd(1,1,0));
    RaySolidClassification solid;
    const Ray alongFace = Ray::fromAffine(Vector3Dd(-2,1,0), Vector3Dd(1,0,0));
    RayCrossingTestCollector overlap;
    RayCrossingTestCollector parallelMiss;
    Box invalid(2,-2,2);

    // Action
    const RayCrossingSupport::Value tangentSupport = box.emitRayCrossings(corner, RayCrossingQuery(0,4), tangent);
    const RaySolidQueryStatus::Value tangentStatus = box.classifyRay(corner, RayCrossingQuery(0,4), solid);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, tangentSupport);
    ASSERT_EQ(1, tangent.roots.size());
    EXPECT_DOUBLE_EQ(1, tangent.roots.get(0));
    EXPECT_EQ(RayCrossingKind::Tangent, tangent.kinds.get(0));
    ASSERT_EQ(RaySolidQueryStatus::Supported, tangentStatus);
    ASSERT_EQ(1, solid.getInsideSegments().size());
    EXPECT_FALSE(solid.getInsideSegments().get(0));

    // Action
    const RayCrossingSupport::Value overlapSupport = box.emitRayCrossings(alongFace, RayCrossingQuery(0,4), overlap);
    const RaySolidQueryStatus::Value overlapStatus = box.classifyRay(alongFace, RayCrossingQuery(0,4), solid);
    const RayFirstHitStatus::Value withoutDirection = box.queryFirstHit(
        Ray::fromAffine(Vector3Dd(), Vector3Dd()), RayCrossingQuery(0,4), NULL);
    const RayFirstHitStatus::Value withTolerance = box.queryFirstHit(
        corner, RayCrossingQuery(0,4,0.001), NULL);
    const RayFirstHitStatus::Value overflowed = box.queryFirstHit(
        Ray::fromAffine(Vector3Dd(-1e300,0,0), Vector3Dd(1,0,0)),
        RayCrossingQuery(0,Double::POSITIVE_INFINITY), NULL);
    const RayCrossingSupport::Value parallelSupport = box.emitRayCrossings(
        Ray::fromAffine(Vector3Dd(0,2,0), Vector3Dd(1,0,0)),
        RayCrossingQuery(0,4), parallelMiss);
    const RayFirstHitStatus::Value invalidBox = invalid.queryFirstHit(corner, RayCrossingQuery(0,4), NULL);

    // Assert
    EXPECT_EQ(RayCrossingSupport::Indeterminate, overlapSupport);
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, overlapStatus);
    EXPECT_TRUE(solid.getInsideSegments().isEmpty());
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, withoutDirection);
    EXPECT_EQ(RayFirstHitStatus::Unsupported, withTolerance);
    EXPECT_EQ(RayFirstHitStatus::Indeterminate, overflowed);
    EXPECT_EQ(RayCrossingSupport::Supported, parallelSupport);
    EXPECT_TRUE(parallelMiss.roots.isEmpty());
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, invalidBox);
}

TEST(BoxTest, EuclideanContainmentBoundsAndIndependentCopy) {
    // 1. Arrange
    Box box(2,4,6);

    // Action
    const GeometryContainment::Value inside = box.classifyPoint(Vector3Dd(0,0,0), 0);
    const GeometryContainment::Value face = box.classifyPoint(Vector3Dd(1,0,0), 0);
    const GeometryContainment::Value nearTheEdge = box.classifyPoint(Vector3Dd(1.05,2.05,0), 0.1);
    const GeometryContainment::Value besideTheEdge = box.classifyPoint(Vector3Dd(1.08,2.08,0), 0.1);
    const GeometryContainment::Value negativeTolerance = box.classifyPoint(Vector3Dd(), -1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, inside);
    EXPECT_EQ(GeometryContainment::Boundary, face);
    EXPECT_EQ(GeometryContainment::Boundary, nearTheEdge);
    EXPECT_EQ(GeometryContainment::Outside, besideTheEdge);
    EXPECT_EQ(GeometryContainment::InvalidInput, negativeTolerance);

    // Action
    GeometryBounds bounds;
    box.getBounds(bounds);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_DOUBLE_EQ(-1, bounds.getMinimum().x());
    EXPECT_DOUBLE_EQ(3, bounds.getMaximum().z());

    // Action
    Geometry* copy = box.copyGeometry();

    // Assert
    ASSERT_NE(NULL, copy);

    // Action
    box.setSize(4,4,4);
    const GeometryContainment::Value copiedOutside = copy->classifyPoint(Vector3Dd(1.5,0,0), 0);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside, copiedOutside);
    delete copy;
}

TEST(BoxTest, ArbitraryBoundsAndParallelPolicy) {
    // 1. Arrange
    const Vector3Dd minimum(-2,-1,-3), maximum(4,3,1);
    double entry = Double::NEGATIVE_INFINITY, exit = Double::POSITIVE_INFINITY;
    BOOLEAN overlap = FALSE;

    // Action
    const RayFirstHitStatus::Value crossed = Box::intersectBounds(Vector3Dd(-4,0,0), Vector3Dd(1,0,0),
        minimum, maximum, 0, TRUE, entry, exit, overlap);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, crossed);
    EXPECT_DOUBLE_EQ(2, entry);
    EXPECT_DOUBLE_EQ(8, exit);
    EXPECT_FALSE(overlap);

    // Action
    entry = 0;
    exit = Double::POSITIVE_INFINITY;
    const RayFirstHitStatus::Value parallelMiss = Box::intersectBounds(Vector3Dd(5,0,0),
        Vector3Dd(-1e-8,1,0), minimum, maximum, 1e-7, FALSE, entry, exit, overlap);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Miss, parallelMiss);

    // Action
    entry = Double::NEGATIVE_INFINITY;
    exit = Double::POSITIVE_INFINITY;
    const RayFirstHitStatus::Value alongTheFace = Box::intersectBounds(Vector3Dd(-4,3,0), Vector3Dd(1,0,0),
        minimum, maximum, 0, TRUE, entry, exit, overlap);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, alongTheFace);
    EXPECT_TRUE(overlap);
}

TEST(BoxTest, given_aRayThatStartsOnAFace_when_itEnters_then_itHitsTheOppositeFace) {
    // 1. Arrange
    const Box box(2, 2, 2);
    const double roundings[5] = {-5e-7, -1e-12, 0, 1e-12, 5e-7};

    for ( int axis = 0; axis < 3; axis++ ) {
        for ( int side = -1; side <= 1; side += 2 ) {
            for ( int i = 0; i < 5; i++ ) {
                const Vector3Dd inside(axis == 0 ? -side : 0, axis == 1 ? -side : 0, axis == 2 ? -side : 0);
                const Ray ray(inside.multiply(-1 + roundings[i]), inside);
                RayHit hit;

                // Action
                const BOOLEAN found = box.doIntersectionFirstHit(ray, &hit);

                // Assert
                ASSERT_TRUE(found);
                EXPECT_NEAR(2, hit.getRay()->getT(), 1e-6);
                EXPECT_NEAR(0, hit.getNormal().subtract(inside).length(), 1e-12);
            }
        }
    }
}

VITRAL_TEST_MAIN()
