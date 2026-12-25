#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"

TEST(BoxTest, InstancePreservesAffineParameterAndProvenance) {
    // 1. Arrange
    Box box(2,2,2);
    SimpleBody body;
    body.setGeometryReference(&box);
    body.setPosition(Vector3Dd(10,0,0));
    body.setScale(Vector3Dd(-2,3,1));
    const Ray ray = Ray::fromAffine(Vector3Dd(4,0,0), Vector3Dd(2,0,0));
    GeometryQueryWorkspace workspace;
    RayInstanceStep step;

    // Action
    const RaySolidQueryStatus status =
        body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());
    // Certified under the reflected nonuniform placement: world x in [8,12],
    // y in [-3,3], z in [-1,1].
    const GeometryContainment containment1 = body.classifyPoint(Vector3Dd(10,0,0), 0.1);
    const GeometryContainment containment2 = body.classifyPoint(Vector3Dd(12.05,0,0), 0.1);
    const GeometryContainment containment3 = body.classifyPoint(Vector3Dd(10,2.95,0), 0.1);
    const GeometryContainment containment4 = body.classifyPoint(Vector3Dd(7.8,0,0), 0.1);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status);
    ASSERT_EQ(2, workspace.solidResult().getBoundaries().size());
    EXPECT_DOUBLE_EQ(2, workspace.solidResult().getBoundaries().get(0).getT());
    EXPECT_DOUBLE_EQ(4, workspace.solidResult().getBoundaries().get(1).getT());
    EXPECT_EQ(&box, workspace.solidResult().getBoundaries().get(0).getGeometry());
    ASSERT_TRUE(workspace.solidResult().getBoundaries().get(0).getInstance(0, step));
    EXPECT_EQ(&body, step.getInstance());
    EXPECT_EQ(GeometryContainment::Inside, containment1);
    EXPECT_EQ(GeometryContainment::Boundary, containment2);
    EXPECT_EQ(GeometryContainment::Boundary, containment3);
    EXPECT_EQ(GeometryContainment::Outside, containment4);
}

TEST(BoxTest, ArbitraryBoundsSupportSharedSolidQueriesAndDeferredDetail) {
    // 1. Arrange
    Box box(Vector3Dd(-2,-1,-3),Vector3Dd(4,3,1));
    const Ray ray=Ray::fromAffine(Vector3Dd(-4,0,0),Vector3Dd(1,0,0));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    RayBoundary boundary;
    RayHit deferred(RayHit::DETAIL_NORMAL,false);
    RaySolidClassification result;
    Geometry* clone=box.copyGeometry();
    GeometryBounds copied;

    // Action
    const RayFirstHitStatus status1 = box.queryFirstHit(ray,RayCrossingQuery(0,10),&hit,&boundary);
    const RaySolidQueryStatus status2 = box.classifyRay(ray,RayCrossingQuery(0,10),result);
    const GeometryContainment containment = box.classifyPoint(Vector3Dd(0,0,0),0);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit,status1);
    EXPECT_DOUBLE_EQ(2,boundary.getT()); EXPECT_EQ(&box,boundary.getGeometry());
    EXPECT_DOUBLE_EQ(-2,hit.getPoint().x()); EXPECT_DOUBLE_EQ(-1,hit.getNormal().x());

    // Action
    boundary.setNormalReversed(true);
    const RayFirstHitStatus status3 = box.querySurfaceDetail(ray,boundary,&deferred);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit,status3);
    EXPECT_DOUBLE_EQ(1,deferred.getNormal().x());
    ASSERT_EQ(RaySolidQueryStatus::Supported,status2);
    ASSERT_EQ(2,result.getBoundaries().size()); ASSERT_EQ(3,result.getInsideSegments().size());
    EXPECT_DOUBLE_EQ(2,result.getBoundaries().get(0).getT()); EXPECT_DOUBLE_EQ(8,result.getBoundaries().get(1).getT());
    EXPECT_FALSE(result.getInsideSegments().get(0)); EXPECT_TRUE(result.getInsideSegments().get(1));
    EXPECT_FALSE(result.getInsideSegments().get(2));
    EXPECT_EQ(GeometryContainment::Inside,containment);

    // Action
    const bool intersects = box.doIntersectionFirstHit(ray,&hit);

    // Assert
    ASSERT_TRUE(intersects); EXPECT_DOUBLE_EQ(-2,hit.getPoint().x()); ASSERT_NE(nullptr,clone);

    // Action
    clone->getBounds(copied);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite,copied.getKind());
    EXPECT_DOUBLE_EQ(-2,copied.getMinimum().x()); EXPECT_DOUBLE_EQ(4,copied.getMaximum().x());
    delete clone;

    // Action
    box.getRawBounds()[0]=Vector3Dd(-1,-1,-3);
    const RayFirstHitStatus status4 =
        box.queryFirstHit(ray,RayCrossingQuery(0,10),nullptr,&boundary);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit,status4);
    EXPECT_DOUBLE_EQ(3,boundary.getT());
}

TEST(BoxTest, FirstHitCrossingsAndClippedSolidShareAffineParameters) {
    // 1. Arrange
    Box box(2,2,2);
    const Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    RayCrossingTestCollector hits;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    RayBoundary boundary;
    RaySolidClassification solid;

    // Action
    const RayCrossingSupport support = box.emitRayCrossings(ray, RayCrossingQuery(0,4), hits);
    const RayFirstHitStatus status1 =
        box.queryFirstHit(ray, RayCrossingQuery(0,4), &hit, &boundary);
    const RaySolidQueryStatus status2 = box.classifyRay(ray, RayCrossingQuery(1.1,1.9), solid);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, support);
    ASSERT_EQ(2, hits.roots.size());
    EXPECT_DOUBLE_EQ(1, hits.roots.get(0));
    EXPECT_DOUBLE_EQ(2, hits.roots.get(1));
    EXPECT_EQ(RayCrossing::Kind::Entering, hits.kinds.get(0));
    EXPECT_EQ(RayCrossing::Kind::Leaving, hits.kinds.get(1));
    ASSERT_EQ(RayFirstHitStatus::Hit, status1);
    EXPECT_DOUBLE_EQ(1, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(-1, hit.getPoint().x());
    EXPECT_DOUBLE_EQ(-1, hit.getNormal().x());
    EXPECT_EQ(&box, boundary.getGeometry());
    EXPECT_TRUE(hit.isDetailAvailabilityKnown());
    EXPECT_EQ(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, hit.getAvailableDetailMask());

    // Action
    const RayFirstHitStatus status3 = box.queryFirstHit(ray, RayCrossingQuery(1.1,1.9), &hit);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Miss, status3);
    ASSERT_EQ(RaySolidQueryStatus::Supported, status2);
    ASSERT_EQ(1, solid.getInsideSegments().size());
    EXPECT_TRUE(solid.getInsideSegments().get(0));
    EXPECT_TRUE(solid.getBoundaries().isEmpty());

    // Action
    const RaySolidQueryStatus status4 = box.classifyRay(ray, RayCrossingQuery(1,2), solid);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status4);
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
    const RayCrossingSupport support1 =
        box.emitRayCrossings(corner, RayCrossingQuery(0,4), tangent);
    const RaySolidQueryStatus status1 = box.classifyRay(corner, RayCrossingQuery(0,4), solid);
    const RayCrossingSupport support2 =
        box.emitRayCrossings(alongFace, RayCrossingQuery(0,4), overlap);
    const RayFirstHitStatus status2 = box.queryFirstHit(
        Ray::fromAffine(Vector3Dd(), Vector3Dd()), RayCrossingQuery(0,4), nullptr);
    const RayFirstHitStatus status3 = box.queryFirstHit(
        corner, RayCrossingQuery(0,4,0.001), nullptr);
    const RayFirstHitStatus status4 = box.queryFirstHit(
        Ray::fromAffine(Vector3Dd(-1e300,0,0), Vector3Dd(1,0,0)),
        RayCrossingQuery(0,java::Double::POSITIVE_INFINITY), nullptr);
    const RayCrossingSupport support3 = box.emitRayCrossings(
        Ray::fromAffine(Vector3Dd(0,2,0), Vector3Dd(1,0,0)),
        RayCrossingQuery(0,4), parallelMiss);
    const RayFirstHitStatus status5 = invalid.queryFirstHit(corner, RayCrossingQuery(0,4), nullptr);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, support1);
    ASSERT_EQ(1, tangent.roots.size());
    EXPECT_DOUBLE_EQ(1, tangent.roots.get(0));
    EXPECT_EQ(RayCrossing::Kind::Tangent, tangent.kinds.get(0));
    ASSERT_EQ(RaySolidQueryStatus::Supported, status1);
    ASSERT_EQ(1, solid.getInsideSegments().size());
    EXPECT_FALSE(solid.getInsideSegments().get(0));
    EXPECT_EQ(RayCrossingSupport::Indeterminate, support2);

    // Action
    const RaySolidQueryStatus status6 = box.classifyRay(alongFace, RayCrossingQuery(0,4), solid);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, status6);
    EXPECT_TRUE(solid.getInsideSegments().isEmpty());
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, status2);
    EXPECT_EQ(RayFirstHitStatus::Unsupported, status3);
    EXPECT_EQ(RayFirstHitStatus::Indeterminate, status4);
    EXPECT_EQ(RayCrossingSupport::Supported, support3);
    EXPECT_TRUE(parallelMiss.roots.isEmpty());
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, status5);
}

TEST(BoxTest, EuclideanContainmentBoundsAndIndependentCopy) {
    // 1. Arrange
    Box box(2,4,6);
    GeometryBounds bounds;
    box.getBounds(bounds);

    // Action
    const GeometryContainment containment1 = box.classifyPoint(Vector3Dd(0,0,0), 0);
    const GeometryContainment containment2 = box.classifyPoint(Vector3Dd(1,0,0), 0);
    const GeometryContainment containment3 = box.classifyPoint(Vector3Dd(1.05,2.05,0), 0.1);
    const GeometryContainment containment4 = box.classifyPoint(Vector3Dd(1.08,2.08,0), 0.1);
    const GeometryContainment containment5 = box.classifyPoint(Vector3Dd(), -1);
    Geometry* copy = box.copyGeometry();

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, containment1);
    EXPECT_EQ(GeometryContainment::Boundary, containment2);
    EXPECT_EQ(GeometryContainment::Boundary, containment3);
    EXPECT_EQ(GeometryContainment::Outside, containment4);
    EXPECT_EQ(GeometryContainment::InvalidInput, containment5);
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_DOUBLE_EQ(-1, bounds.getMinimum().x());
    EXPECT_DOUBLE_EQ(3, bounds.getMaximum().z());
    ASSERT_NE(nullptr, copy);

    // Action
    box.setSize(4,4,4);
    const GeometryContainment containment6 = copy->classifyPoint(Vector3Dd(1.5,0,0), 0);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside, containment6);
    delete copy;
}

TEST(BoxTest, ArbitraryBoundsAndParallelPolicy) {
    // 1. Arrange
    const Vector3Dd minimum(-2,-1,-3), maximum(4,3,1);
    double entry = java::Double::NEGATIVE_INFINITY, exit = java::Double::POSITIVE_INFINITY;
    bool overlap = false;

    // Action
    const RayFirstHitStatus status1 = Box::intersectBounds(Vector3Dd(-4,0,0), Vector3Dd(1,0,0),
        minimum, maximum, 0, true, entry, exit, overlap);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status1);
    EXPECT_DOUBLE_EQ(2, entry);
    EXPECT_DOUBLE_EQ(8, exit);
    EXPECT_FALSE(overlap);

    // Action
    entry = 0; exit = java::Double::POSITIVE_INFINITY;
    const RayFirstHitStatus status2 = Box::intersectBounds(Vector3Dd(5,0,0),
        Vector3Dd(-1e-8,1,0), minimum, maximum, 1e-7, false, entry, exit, overlap);
    entry = java::Double::NEGATIVE_INFINITY;
    exit = java::Double::POSITIVE_INFINITY;
    const RayFirstHitStatus status3 = Box::intersectBounds(Vector3Dd(-4,3,0), Vector3Dd(1,0,0),
        minimum, maximum, 0, true, entry, exit, overlap);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Miss, status2);
    ASSERT_EQ(RayFirstHitStatus::Hit, status3);
    EXPECT_TRUE(overlap);
}

// The overloads that return a new ray; the caller deletes it
static void expectRayOfTheHit(const Ray* hit, const Ray* miss, double t) {
    ASSERT_NE(nullptr, hit);
    EXPECT_NEAR(t, hit->getT(), 1e-9);
    EXPECT_EQ(nullptr, miss);
    delete hit;
}

TEST(BoxTest, given_aRay_when_theRayOfTheHitIsAsked_then_itHasItsDistanceOrThereIsNone) {
    // 1. Arrange
    const Box box(2, 2, 2);
    const Sphere sphere(1);
    const Tube tube(0.5, 1, 2);
    const Prism prism(4, std::sqrt(2.0), 2);
    VoxelVolume voxels;
    ASSERT_TRUE(voxels.init(1, 1, 1));
    voxels.putVoxel(0, 0, 0, (char)200);
    const Ray ray(Vector3Dd(-5, 0, 0.5), Vector3Dd(1, 0, 0));
    const Ray centered(Vector3Dd(-5, 0, 0), Vector3Dd(1, 0, 0));
    const Ray beside(Vector3Dd(-5, 9, 0.5), Vector3Dd(1, 0, 0));

    // Action / Assert
    expectRayOfTheHit(box.doIntersectionFirstHit(ray), box.doIntersectionFirstHit(beside), 4);
    expectRayOfTheHit(sphere.doIntersectionFirstHit(centered), sphere.doIntersectionFirstHit(beside), 4);
    expectRayOfTheHit(tube.doIntersectionFirstHit(ray), tube.doIntersectionFirstHit(beside), 4);
    expectRayOfTheHit(voxels.doIntersectionFirstHit(ray), voxels.doIntersectionFirstHit(beside), 4);
    const Ray* prismHit = prism.doIntersectionFirstHit(ray);
    ASSERT_NE(nullptr, prismHit);
    EXPECT_LE(prismHit->getT(), 4 + 1e-9);
    EXPECT_GE(prismHit->getT(), 5 - std::sqrt(2.0) - 1e-9);
    EXPECT_EQ(nullptr, prism.doIntersectionFirstHit(beside));
    delete prismHit;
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
                const bool found = box.doIntersectionFirstHit(ray, &hit);

                // Assert
                ASSERT_TRUE(found);
                EXPECT_NEAR(2, hit.getRay()->getT(), 1e-6);
                EXPECT_NEAR(0, hit.getNormal().subtract(inside).length(), 1e-12);
            }
        }
    }
}
