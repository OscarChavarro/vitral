#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/GeometryWorkspaceTestWorker.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossing.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingKind.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RayInstanceStep.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(GeometryTest, DistinguishesUnsupportedMissAndInvalidInput) {
    // 1. Arrange
    Sphere sphere(1);
    const Geometry* geometry = &sphere;
    Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    GeometryQueryWorkspace workspace;
    RayHit& hit = workspace.hitResult();
    hit.reset(RayHit::DETAIL_POINT);
    RayBoundary firstBoundary;
    Torus unsupported(2,1);

    // Action
    const RayFirstHitStatus::Value hitStatus = geometry->queryFirstHit(ray, RayCrossingQuery(1.25,2), &hit, &firstBoundary);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Hit, hitStatus);
    EXPECT_EQ(&sphere, firstBoundary.getGeometry());
    EXPECT_DOUBLE_EQ(2, firstBoundary.getT());
    EXPECT_FALSE(firstBoundary.isNormalReversed());
    EXPECT_DOUBLE_EQ(2, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(1, hit.getPoint().x());
    EXPECT_TRUE(hit.isDetailAvailabilityKnown());
    EXPECT_EQ(((int)(RayHit::DETAIL_POINT)), hit.getAvailableDetailMask());

    // Action
    const RayFirstHitStatus::Value missStatus = geometry->queryFirstHit(ray, RayCrossingQuery(1.25,1.75), &hit, &firstBoundary);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Miss, missStatus);
    EXPECT_EQ(NULL, firstBoundary.getGeometry());
    EXPECT_FALSE(hit.hasHitDistance());

    // Action
    const RayFirstHitStatus::Value emptyRangeStatus = geometry->queryFirstHit(ray, RayCrossingQuery(2,1), &hit);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, emptyRangeStatus);

    // Action
    ray.setDirection(Vector3Dd(0,0,0));
    const RayFirstHitStatus::Value zeroDirectionStatus = geometry->queryFirstHit(ray, RayCrossingQuery(0,3), &hit);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, zeroDirectionStatus);

    // Action
    ray.setDirection(Vector3Dd(1e300,0,0));
    const RayFirstHitStatus::Value overflowedStatus = geometry->queryFirstHit(ray, RayCrossingQuery(0,3), &hit);
    const RayFirstHitStatus::Value unsupportedStatus = unsupported.queryFirstHit(ray, RayCrossingQuery(0,3), &hit);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Indeterminate, overflowedStatus);
    EXPECT_EQ(RayFirstHitStatus::Unsupported, unsupportedStatus);
}

TEST(GeometryTest, WorkspaceAndExtensibleProvenanceAreIndependent) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody instance;
    instance.setGeometryReference(&sphere);
    GeometryQueryWorkspace workspace;
    Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    Matrix4x4d forward = Matrix4x4d().translation(1,2,3);
    Matrix4x4d inverse = Matrix4x4d().translation(-1,-2,-3);
    RayInstanceStep step(&instance, forward, inverse);

    // Action
    const RaySolidQueryStatus::Value status = sphere.classifyRay(ray, RayCrossingQuery(0,3), workspace.solidResult());

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status);
    ASSERT_EQ(2L, workspace.solidResult().getBoundaries().size());
    RaySolidBoundary& boundary = workspace.solidResult().getBoundaries().get(0);
    EXPECT_EQ(&sphere, boundary.getGeometry());
    EXPECT_EQ(-1, boundary.getProvenance().getSurfaceIndex());

    // Action
    const BOOLEAN accepted = boundary.getProvenance().setSurfaceIndex(7);
    const BOOLEAN rejected = boundary.getProvenance().setSurfaceIndex(-2);

    // Assert
    ASSERT_TRUE(accepted);
    EXPECT_FALSE(rejected);

    // Action
    boundary.setNormalReversed(TRUE);
    BOOLEAN appended[32];
    int i;
    for (i = 0; i < 32; i++) appended[i] = boundary.appendInstance(step);
    const BOOLEAN appendedPastTheLimit = boundary.appendInstance(RayInstanceStep());

    // Assert
    for (i = 0; i < 32; i++) ASSERT_TRUE(appended[i]);
    EXPECT_FALSE(appendedPastTheLimit);
    EXPECT_EQ(32L, boundary.getInstanceCount());

    // Action
    RaySolidBoundary copied(boundary);
    boundary.clearInstances();

    // Assert
    EXPECT_EQ(7, boundary.getProvenance().getSurfaceIndex());
    EXPECT_EQ(32L, copied.getInstanceCount());
    EXPECT_EQ(7, copied.getProvenance().getSurfaceIndex());
    EXPECT_TRUE(copied.isNormalReversed());

    // Action
    RayInstanceStep recovered;
    const BOOLEAN lastFound = copied.getInstance(31, recovered);

    // Assert
    ASSERT_TRUE(lastFound);
    EXPECT_EQ(&instance, recovered.getInstance());
    EXPECT_DOUBLE_EQ(1, recovered.getChildToParent().multiply(Vector3Dd()).x());
    EXPECT_DOUBLE_EQ(0, recovered.getParentToChild().multiply(recovered.getChildToParent().multiply(Vector3Dd())).x());

    // Action
    const BOOLEAN foundPastTheEnd = copied.getInstance(32, recovered);

    // Assert
    EXPECT_FALSE(foundPastTheEnd);

    // Action
    workspace.clear();

    // Assert
    EXPECT_TRUE(workspace.solidResult().getBoundaries().isEmpty());
    EXPECT_EQ(GeometryBounds::Kind::Unsupported, workspace.boundsResult().getKind());
    EXPECT_FALSE(workspace.hitResult().hasHitDistance());
    EXPECT_EQ(32L, copied.getInstanceCount());
}

TEST(GeometryTest, SceneInstancePreservesAffineParameterAndProvenance) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setPosition(Vector3Dd(10,0,0));
    body.setScale(Vector3Dd(-2,3,1));
    Ray ray = Ray::fromAffine(Vector3Dd(4,0,0), Vector3Dd(2,0,0));
    GeometryQueryWorkspace workspace;

    // Action
    const RaySolidQueryStatus::Value status = body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status);
    ASSERT_EQ(2L, workspace.solidResult().getBoundaries().size());
    EXPECT_DOUBLE_EQ(2, workspace.solidResult().getBoundaries().get(0).getT());
    EXPECT_DOUBLE_EQ(4, workspace.solidResult().getBoundaries().get(1).getT());
    EXPECT_EQ(&sphere, workspace.solidResult().getBoundaries().get(0).getGeometry());

    // Action
    RayInstanceStep step;
    const BOOLEAN stepFound = workspace.solidResult().getBoundaries().get(0).getInstance(0, step);

    // Assert
    ASSERT_TRUE(stepFound);
    EXPECT_EQ(&body, step.getInstance());
    const Vector3Dd worldPoint = ray.getOrigin().add(ray.getDirection().multiply(2));
    const Vector3Dd localPoint = step.getParentToChild().multiply(worldPoint);
    EXPECT_DOUBLE_EQ(1, localPoint.x());
    EXPECT_DOUBLE_EQ(worldPoint.x(), step.getChildToParent().multiply(localPoint).x());

    // Action
    body.setScale(Vector3Dd(0,3,1));
    const RaySolidQueryStatus::Value singularStatus = body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::InvalidInput, singularStatus);
    EXPECT_TRUE(workspace.solidResult().getBoundaries().isEmpty());
}

TEST(GeometryTest, PointContainmentSeparatesBoundaryAndUnsupported) {
    // 1. Arrange
    Sphere sphere(1);
    const Geometry* geometry = &sphere;
    Sphere tiny(1e-300);
    Torus unsupported(2,1);

    // Action
    const GeometryContainment::Value center = geometry->classifyPoint(Vector3Dd(0,0,0), 0);
    const GeometryContainment::Value surface = geometry->classifyPoint(Vector3Dd(1,0,0), 0);
    const GeometryContainment::Value withinTolerance = geometry->classifyPoint(Vector3Dd(1.01,0,0), 0.02);
    const GeometryContainment::Value outside = geometry->classifyPoint(Vector3Dd(2,0,0), 0);
    const GeometryContainment::Value negativeTolerance = geometry->classifyPoint(Vector3Dd(), -1);
    const GeometryContainment::Value notANumberTolerance = geometry->classifyPoint(Vector3Dd(), Double::NaN);
    const GeometryContainment::Value overflowed = geometry->classifyPoint(Vector3Dd(1e300,0,0), 0);
    const GeometryContainment::Value underflowed = tiny.classifyPoint(Vector3Dd(2e-300,0,0), 0);
    const GeometryContainment::Value unsupportedGeometry = unsupported.classifyPoint(Vector3Dd(), 0);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, center);
    EXPECT_EQ(GeometryContainment::Boundary, surface);
    EXPECT_EQ(GeometryContainment::Boundary, withinTolerance);
    EXPECT_EQ(GeometryContainment::Outside, outside);
    EXPECT_EQ(GeometryContainment::InvalidInput, negativeTolerance);
    EXPECT_EQ(GeometryContainment::InvalidInput, notANumberTolerance);
    EXPECT_EQ(GeometryContainment::Indeterminate, overflowed);
    EXPECT_EQ(GeometryContainment::Indeterminate, underflowed);
    EXPECT_EQ(GeometryContainment::Unsupported, unsupportedGeometry);
}

TEST(GeometryTest, CrossingFailuresAreNotReportedAsMisses) {
    // 1. Arrange
    Sphere sphere(1);
    RayCrossingTestCollector crossings;
    Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(0,0,0));

    // Action
    const RayCrossingSupport::Value zeroDirectionSupport = sphere.emitRayCrossings(ray, RayCrossingQuery(0,3), crossings);

    // Assert
    EXPECT_EQ(RayCrossingSupport::InvalidInput, zeroDirectionSupport);

    // Action
    ray.setDirection(Vector3Dd(1e300,0,0));
    const RayCrossingSupport::Value overflowedSupport = sphere.emitRayCrossings(ray, RayCrossingQuery(0,3), crossings);

    // Assert
    EXPECT_EQ(RayCrossingSupport::Indeterminate, overflowedSupport);
    EXPECT_TRUE(crossings.roots.isEmpty());
}

TEST(GeometryTest, ShearRoundTripPreservesTheRayParameter) {
    // 1. Arrange
    Sphere sphere(1);
    const Matrix4x4d shear = Matrix4x4d::identityMatrix().withVal(0,1,0.5);
    const Matrix4x4d inverse = Matrix4x4d::identityMatrix().withVal(0,1,-0.5);
    const Ray local = Ray::fromAffine(Vector3Dd(-3,0.5,0), Vector3Dd(2,0,0));
    const Ray world = Ray::fromAffine(shear.multiply(local.getOrigin()),
        shear.withoutTranslation().multiply(local.getDirection()));
    const Ray recovered = Ray::fromAffine(inverse.multiply(world.getOrigin()),
        inverse.withoutTranslation().multiply(world.getDirection()));
    RayHit localHit(RayHit::DETAIL_POINT, FALSE);
    RayHit recoveredHit(RayHit::DETAIL_POINT, FALSE);

    // Action
    const RayFirstHitStatus::Value localStatus = sphere.queryFirstHit(local, RayCrossingQuery(0,4), &localHit);
    const RayFirstHitStatus::Value recoveredStatus = sphere.queryFirstHit(recovered, RayCrossingQuery(0,4), &recoveredHit);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, localStatus);
    ASSERT_EQ(RayFirstHitStatus::Hit, recoveredStatus);
    EXPECT_DOUBLE_EQ(localHit.getHitDistance(), recoveredHit.getHitDistance());
    const Vector3Dd expected = shear.multiply(localHit.getPoint());
    const Vector3Dd worldAtT = world.getOrigin().add(world.getDirection().multiply(recoveredHit.getHitDistance()));
    EXPECT_DOUBLE_EQ(expected.x(), worldAtT.x());
    EXPECT_DOUBLE_EQ(expected.y(), worldAtT.y());
}

TEST(GeometryTest, SurfaceEventsUseTheSameExtensibleProvenanceModel) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    RayCrossing event(1, &sphere, RayCrossingKind::Entering);
    RayInstanceStep step(&body, Matrix4x4d(), Matrix4x4d());
    ASSERT_TRUE(event.getProvenance().setSurfaceIndex(3));
    ASSERT_TRUE(event.getProvenance().appendInstance(step));
    event.setNormalReversed(TRUE);

    // Action
    RayCrossing copy(event);

    // Assert
    EXPECT_TRUE(copy.isNormalReversed());

    // Action
    event.getProvenance().clear();

    // Assert
    EXPECT_EQ(-1, event.getProvenance().getSurfaceIndex());
    EXPECT_EQ(3, copy.getProvenance().getSurfaceIndex());
    EXPECT_EQ(1L, copy.getProvenance().getInstanceCount());

    // Action
    RayInstanceStep restored;
    const BOOLEAN stepFound = copy.getProvenance().getInstance(0, restored);

    // Assert
    ASSERT_TRUE(stepFound);
    EXPECT_EQ(&body, restored.getInstance());
}

TEST(GeometryTest, SeparateWorkerWorkspacesCanRunConcurrently) {
    // 1. Arrange
    Sphere sphere(1);
    GeometryWorkspaceTestWorker first(&sphere), second(&sphere);

    // Action
#ifndef VITRAL_WITHOUT_PTHREADS
    Thread firstThread(&first), secondThread(&second);
    firstThread.start();
    secondThread.start();
    firstThread.join();
    secondThread.join();
#else
    // C++ port note: a single threaded build starts no thread (see
    // PosixThreads.h); the workers run one after the other
    first.run();
    second.run();
#endif

    // Assert
    EXPECT_TRUE(first.passed());
    EXPECT_TRUE(second.passed());
    EXPECT_NE(NULL, first.boundaryStorage());
    EXPECT_NE(NULL, second.boundaryStorage());
    EXPECT_NE(first.boundaryStorage(), second.boundaryStorage());
}

TEST(GeometryTest, NestedWorkspaceScratchIsStableAndRequiresLifoRelease) {
    // 1. Arrange
    int i;
    GeometryQueryWorkspace workspace;
    ArrayList<RaySolidClassification*> acquired;
    for (i = 0; i < 32; i++) {
        RaySolidClassification* slot = workspace.acquireSolidScratch();
        ASSERT_NE(NULL, slot);
        slot->getInsideSegments().add(TRUE);
        acquired.add(slot);
    }

    // Action
    const BOOLEAN releasedOutOfOrder = workspace.releaseSolidScratch(acquired.get(0));

    // Assert
    EXPECT_FALSE(releasedOutOfOrder);
    EXPECT_TRUE(acquired.get(0)->getInsideSegments().get(0));

    // Action
    BOOLEAN released[32];
    for (i = 31; i >= 0; i--) released[i] = workspace.releaseSolidScratch(acquired.get(i));
    RaySolidClassification* reused = workspace.acquireSolidScratch();

    // Assert
    for (i = 31; i >= 0; i--) ASSERT_TRUE(released[i]);
    EXPECT_EQ(acquired.get(0), reused);
    EXPECT_TRUE(reused->getInsideSegments().isEmpty());

    // Action
    workspace.clear();
    const BOOLEAN releasedAfterClear = workspace.releaseSolidScratch(reused);
    RaySolidClassification* acquiredAfterClear = workspace.acquireSolidScratch();

    // Assert
    EXPECT_FALSE(releasedAfterClear);
    EXPECT_EQ(reused, acquiredAfterClear);
}

TEST(GeometryTest, SceneContainmentHasExplicitWorldTolerancePolicy) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setPosition(Vector3Dd(10,0,0));
    body.setScale(Vector3Dd(-2,3,1));
    GeometryQueryWorkspace workspace;
    Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(1,0,0));

    // Action
    const GeometryContainment::Value center = body.classifyPoint(Vector3Dd(10,0,0), 0);
    const GeometryContainment::Value surface = body.classifyPoint(Vector3Dd(8,0,0), 0);
    const GeometryContainment::Value nearTheSurface = body.classifyPoint(Vector3Dd(8.05,0,0), 0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, center);
    EXPECT_EQ(GeometryContainment::Boundary, surface);
    EXPECT_EQ(GeometryContainment::Boundary, nearTheSurface);

    // Action
    body.setScale(Vector3Dd(-2,-2,-2));
    const GeometryContainment::Value nearTheUniformSurface = body.classifyPoint(Vector3Dd(7.95,0,0), 0.1);
    const GeometryContainment::Value negativeTolerance = body.classifyPoint(Vector3Dd(), -1);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary, nearTheUniformSurface);
    EXPECT_EQ(GeometryContainment::InvalidInput, negativeTolerance);

    // Action
    body.setScale(Vector3Dd(0,2,2));
    const GeometryContainment::Value zeroScale = body.classifyPoint(Vector3Dd(), 0);

    // Assert
    EXPECT_EQ(GeometryContainment::InvalidInput, zeroScale);

    // Action
    body.setScale(Vector3Dd(1e-12,2,2));
    const GeometryContainment::Value tinyScale = body.classifyPoint(Vector3Dd(), 0);
    const RaySolidQueryStatus::Value tinyScaleRay = body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());

    // Assert
    EXPECT_EQ(GeometryContainment::Indeterminate, tinyScale);
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, tinyScaleRay);

    // Action
    body.setScale(Vector3Dd(Double::POSITIVE_INFINITY,2,2));
    const GeometryContainment::Value infiniteScale = body.classifyPoint(Vector3Dd(), 0);
    const RaySolidQueryStatus::Value infiniteScaleRay = body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());

    // Assert
    EXPECT_EQ(GeometryContainment::InvalidInput, infiniteScale);
    EXPECT_EQ(RaySolidQueryStatus::InvalidInput, infiniteScaleRay);

    // Action
    body.setScale(Vector3Dd(1,1,1));
    body.setRotation(Matrix4x4d::identityMatrix().withVal(0,0,0));
    const GeometryContainment::Value singularRotation = body.classifyPoint(Vector3Dd(), 0);
    const RaySolidQueryStatus::Value singularRotationRay = body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());

    // Assert
    EXPECT_EQ(GeometryContainment::Indeterminate, singularRotation);
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, singularRotationRay);

    // Action
    body.setRotation(Matrix4x4d::identityMatrix().withVal(0,1,0.5));
    const GeometryContainment::Value shearedRotation = body.classifyPoint(Vector3Dd(), 0);
    const RaySolidQueryStatus::Value shearedRotationRay = body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());

    // Assert
    EXPECT_EQ(GeometryContainment::Indeterminate, shearedRotation);
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, shearedRotationRay);

    // Action
    body.setRotation(Matrix4x4d());
    body.setPosition(Vector3Dd(Double::POSITIVE_INFINITY,0,0));
    const GeometryContainment::Value infinitePosition = body.classifyPoint(Vector3Dd(), 0);
    const RaySolidQueryStatus::Value infinitePositionRay = body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());

    // Assert
    EXPECT_EQ(GeometryContainment::InvalidInput, infinitePosition);
    EXPECT_EQ(RaySolidQueryStatus::InvalidInput, infinitePositionRay);

    // Action
    body.setPosition(Vector3Dd(1e308,0,0));
    body.setScale(Vector3Dd(1e-5,1,1));
    const GeometryContainment::Value hugePosition = body.classifyPoint(Vector3Dd(), 0);
    const RaySolidQueryStatus::Value hugePositionRay = body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());

    // Assert
    EXPECT_EQ(GeometryContainment::Indeterminate, hugePosition);
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, hugePositionRay);
}

TEST(GeometryTest, EllipsoidUsesWorldSpaceToleranceOnMultipleAxes) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody ellipsoid;
    ellipsoid.setGeometryReference(&sphere);
    ellipsoid.setPosition(Vector3Dd(10, 0, 0));
    ellipsoid.setScale(Vector3Dd(3, 2, 1));
    const double tolerance = 0.1;

    // Action
    const GeometryContainment::Value center = ellipsoid.classifyPoint(Vector3Dd(10, 0, 0), tolerance);
    const GeometryContainment::Value nearTheLongAxisInside = ellipsoid.classifyPoint(Vector3Dd(12.95, 0, 0), tolerance);
    const GeometryContainment::Value insideTheLongAxis = ellipsoid.classifyPoint(Vector3Dd(12.8, 0, 0), tolerance);
    const GeometryContainment::Value nearTheLongAxisOutside = ellipsoid.classifyPoint(Vector3Dd(13.05, 0, 0), tolerance);
    const GeometryContainment::Value outsideTheLongAxis = ellipsoid.classifyPoint(Vector3Dd(13.2, 0, 0), tolerance);
    const GeometryContainment::Value nearTheShortAxisInside = ellipsoid.classifyPoint(Vector3Dd(10, 0, 0.95), tolerance);
    const GeometryContainment::Value insideTheShortAxis = ellipsoid.classifyPoint(Vector3Dd(10, 0, 0.8), tolerance);
    const GeometryContainment::Value nearTheShortAxisOutside = ellipsoid.classifyPoint(Vector3Dd(10, 0, 1.05), tolerance);
    const GeometryContainment::Value outsideTheShortAxis = ellipsoid.classifyPoint(Vector3Dd(10, 0, 1.2), tolerance);
    const GeometryContainment::Value certifiedCenter = ellipsoid.classifyPointCertified(Vector3Dd(10, 0, 0), tolerance);
    const GeometryContainment::Value certifiedNearLongInside = ellipsoid.classifyPointCertified(Vector3Dd(12.95, 0, 0), tolerance);
    const GeometryContainment::Value certifiedInsideLong = ellipsoid.classifyPointCertified(Vector3Dd(12.8, 0, 0), tolerance);
    const GeometryContainment::Value certifiedNearLongOutside = ellipsoid.classifyPointCertified(Vector3Dd(13.05, 0, 0), tolerance);
    const GeometryContainment::Value certifiedOutsideLong = ellipsoid.classifyPointCertified(Vector3Dd(13.2, 0, 0), tolerance);
    const GeometryContainment::Value certifiedNearShortInside = ellipsoid.classifyPointCertified(Vector3Dd(10, 0, 0.95), tolerance);
    const GeometryContainment::Value certifiedInsideShort = ellipsoid.classifyPointCertified(Vector3Dd(10, 0, 0.8), tolerance);
    const GeometryContainment::Value certifiedNearShortOutside = ellipsoid.classifyPointCertified(Vector3Dd(10, 0, 1.05), tolerance);
    const GeometryContainment::Value certifiedOutsideShort = ellipsoid.classifyPointCertified(Vector3Dd(10, 0, 1.2), tolerance);
    const GeometryContainment::Value atTheThreshold = ellipsoid.classifyPoint(Vector3Dd(13.1, 0, 0), tolerance);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, center);
    EXPECT_EQ(GeometryContainment::Boundary, nearTheLongAxisInside);
    EXPECT_EQ(GeometryContainment::Inside, insideTheLongAxis);
    EXPECT_EQ(GeometryContainment::Boundary, nearTheLongAxisOutside);
    EXPECT_EQ(GeometryContainment::Outside, outsideTheLongAxis);
    EXPECT_EQ(GeometryContainment::Boundary, nearTheShortAxisInside);
    EXPECT_EQ(GeometryContainment::Inside, insideTheShortAxis);
    EXPECT_EQ(GeometryContainment::Boundary, nearTheShortAxisOutside);
    EXPECT_EQ(GeometryContainment::Outside, outsideTheShortAxis);
    EXPECT_EQ(GeometryContainment::Inside, certifiedCenter);
    EXPECT_EQ(GeometryContainment::Boundary, certifiedNearLongInside);
    EXPECT_EQ(GeometryContainment::Inside, certifiedInsideLong);
    EXPECT_EQ(GeometryContainment::Boundary, certifiedNearLongOutside);
    EXPECT_EQ(GeometryContainment::Outside, certifiedOutsideLong);
    EXPECT_EQ(GeometryContainment::Boundary, certifiedNearShortInside);
    EXPECT_EQ(GeometryContainment::Inside, certifiedInsideShort);
    EXPECT_EQ(GeometryContainment::Boundary, certifiedNearShortOutside);
    EXPECT_EQ(GeometryContainment::Outside, certifiedOutsideShort);
    // Exactly on the tolerance threshold, floating point comparisons must not
    // silently force either boundary or outside when the certificate is unsure.
    EXPECT_EQ(GeometryContainment::Indeterminate, atTheThreshold);

    // Action
    ellipsoid.setScale(Vector3Dd(-3, 2, 1));
    const GeometryContainment::Value reflectedNearTheSurface = ellipsoid.classifyPoint(Vector3Dd(13.05, 0, 0), tolerance);
    const GeometryContainment::Value reflectedOutside = ellipsoid.classifyPoint(Vector3Dd(13.2, 0, 0), tolerance);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary, reflectedNearTheSurface);
    EXPECT_EQ(GeometryContainment::Outside, reflectedOutside);

    // Action
    ellipsoid.setScale(Vector3Dd(0, 2, 1));
    const GeometryContainment::Value zeroScale = ellipsoid.classifyPoint(Vector3Dd(10, 0, 0), tolerance);

    // Assert
    EXPECT_EQ(GeometryContainment::InvalidInput, zeroScale);

    // Action
    ellipsoid.setScale(Vector3Dd(1e-12, 2, 1));
    const GeometryContainment::Value tinyScale = ellipsoid.classifyPoint(Vector3Dd(10, 0, 0), tolerance);

    // Assert
    EXPECT_EQ(GeometryContainment::Indeterminate, tinyScale);
}

TEST(GeometryTest, ShearedEllipsoidUsesWorldSpaceNormalDistance) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody ellipsoid;
    ellipsoid.setGeometryReference(&sphere);
    const Matrix4x4d forward = Matrix4x4d().translation(3, 0, 0).multiply(
        Matrix4x4d::identityMatrix().withVal(0, 1, 0.5)).multiply(Matrix4x4d().scale(2, 1, 1));
    const Matrix4x4d inverse = Matrix4x4d().scale(0.5, 1, 1).multiply(
        Matrix4x4d::identityMatrix().withVal(0, 1, -0.5)).multiply(Matrix4x4d().translation(-3, 0, 0));
    ASSERT_EQ(AffinePlacementStatus::Valid, ellipsoid.setAffinePlacement(forward, inverse));

    // Action
    const GeometryContainment::Value outsideWithinTolerance = ellipsoid.classifyPoint(Vector3Dd(3.5, 1.05, 0), 0.1);
    const GeometryContainment::Value outside = ellipsoid.classifyPoint(Vector3Dd(3.5, 1.2, 0), 0.1);
    const GeometryContainment::Value insideWithinTolerance = ellipsoid.classifyPoint(Vector3Dd(3.5, 0.95, 0), 0.1);

    // Assert
    // At the transformed local point (0, 1, 0), the world normal is (0, 1, 0).
    EXPECT_EQ(GeometryContainment::Boundary, outsideWithinTolerance);
    EXPECT_EQ(GeometryContainment::Outside, outside);
    EXPECT_EQ(GeometryContainment::Boundary, insideWithinTolerance);
}

TEST(GeometryTest, EllipsoidObliqueNormalUsesAWorldSpaceWitness) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody ellipsoid;
    ellipsoid.setGeometryReference(&sphere);
    ellipsoid.setScale(Vector3Dd(3,2,1));
    // (1.8, 1.6, 0) lies on the surface; (1, 2, 0)/sqrt(5) is its
    // outward unit normal. Both offsets have an explicit surface witness.
    const double nx = 1.0 / Math::sqrt(5.0);
    const double ny = 2.0 * nx;

    // Action
    const GeometryContainment::Value outsideWithinTolerance = ellipsoid.classifyPoint(Vector3Dd(1.8 + 0.095*nx, 1.6 + 0.095*ny, 0), 0.1);
    const GeometryContainment::Value insideWithinTolerance = ellipsoid.classifyPoint(Vector3Dd(1.8 - 0.095*nx, 1.6 - 0.095*ny, 0), 0.1);
    const GeometryContainment::Value outside = ellipsoid.classifyPoint(Vector3Dd(1.8 + 0.101*nx, 1.6 + 0.101*ny, 0), 0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary, outsideWithinTolerance);
    EXPECT_EQ(GeometryContainment::Boundary, insideWithinTolerance);
    EXPECT_EQ(GeometryContainment::Outside, outside);
}

TEST(GeometryTest, EllipsoidInteriorNearToleranceIsNotBoundary) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setScale(Vector3Dd(3,2,1));

    // Action
    const GeometryContainment::Value certified = body.classifyPointCertified(Vector3Dd(2.8,0,0), 0.19);
    const GeometryContainment::Value plain = body.classifyPoint(Vector3Dd(2.8,0,0), 0.19);

    // Assert
    // For x > 3 - 1/3 the nearest surface point lies at (3,0,0),
    // so this interior point is 0.2 world units from the surface.
    EXPECT_EQ(GeometryContainment::Inside, certified);
    EXPECT_EQ(GeometryContainment::Inside, plain);
}

TEST(GeometryTest, EllipsoidCenterCanReachBoundaryWithPositiveTolerance) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setScale(Vector3Dd(3,2,1));

    // Action
    const GeometryContainment::Value belowTheRadius = body.classifyPoint(Vector3Dd(),0.9);
    const GeometryContainment::Value certifiedAboveTheRadius = body.classifyPointCertified(Vector3Dd(),1.1);
    const GeometryContainment::Value aboveTheRadius = body.classifyPoint(Vector3Dd(),1.1);
    const GeometryContainment::Value certifiedAtTheRadius = body.classifyPointCertified(Vector3Dd(),1.0);
    const GeometryContainment::Value atTheRadius = body.classifyPoint(Vector3Dd(),1.0);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,belowTheRadius);
    EXPECT_EQ(GeometryContainment::Boundary,certifiedAboveTheRadius);
    EXPECT_EQ(GeometryContainment::Boundary,aboveTheRadius);
    EXPECT_EQ(GeometryContainment::Indeterminate,certifiedAtTheRadius);
    EXPECT_EQ(GeometryContainment::Indeterminate,atTheRadius);
}

TEST(GeometryTest, ExtremeAffineEllipsoidCertifiesBoundaryWhenPossible) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward=Matrix4x4d().scale(1e-12,1,1);
    const Matrix4x4d inverse=Matrix4x4d().scale(1e12,1,1);
    ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));

    // Action
    const GeometryContainment::Value center = body.classifyPoint(Vector3Dd(),1e-15);
    const GeometryContainment::Value certifiedNearTheSurface = body.classifyPointCertified(Vector3Dd(1.05e-12,0,0),1e-13);
    const GeometryContainment::Value nearTheSurface = body.classifyPoint(Vector3Dd(1.05e-12,0,0),1e-13);
    const GeometryContainment::Value centerWithoutTolerance = body.classifyPoint(Vector3Dd(),0);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,center);
    EXPECT_EQ(GeometryContainment::Boundary,certifiedNearTheSurface);
    EXPECT_EQ(GeometryContainment::Boundary,nearTheSurface);
    EXPECT_EQ(GeometryContainment::Inside,centerWithoutTolerance);
}

TEST(GeometryTest, AffineEllipsoidAgreesWithIndependentSurfaceGrid) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward = Matrix4x4d::identityMatrix().withVal(0,0,2).withVal(0,1,0.5);
    const Matrix4x4d inverse = Matrix4x4d::identityMatrix().withVal(0,0,0.5).withVal(0,1,-0.25);
    ASSERT_EQ(AffinePlacementStatus::Valid, body.setAffinePlacement(forward,inverse));
    const Vector3Dd points[] = {Vector3Dd(0,0,0), Vector3Dd(1.1,0.2,0.1),
        Vector3Dd(2.4,0.3,0.2), Vector3Dd(-1.8,0.9,0.4), Vector3Dd(0.5,-0.3,1.4)};
    int definite=0;
    for (int index=0;index<5;++index) {
        double sampled=Double::MAX_VALUE;
        for (int latitude=0;latitude<=180;++latitude) {
            const double theta=Math::PI*latitude/180;
            for (int longitude=0;longitude<360;++longitude) {
                const double phi=2*Math::PI*longitude/360;
                const Vector3Dd u(Math::sin(theta)*Math::cos(phi),
                    Math::sin(theta)*Math::sin(phi),Math::cos(theta));
                const double distance=forward.multiply(u).subtract(points[index]).length();
                if (distance<sampled) sampled=distance;
            }
        }
        // Every surface point is within 0.05 world units of a grid point:
        // ||A||_F < 2.6, and the sum of half angular steps is pi/180.
        const double errorBound=0.05;

        // Action
        const GeometryContainment::Value nearResult=body.classifyPoint(points[index],sampled+errorBound);

        // Assert
        EXPECT_TRUE(nearResult==GeometryContainment::Boundary || nearResult==GeometryContainment::Indeterminate);
        if (nearResult==GeometryContainment::Boundary) ++definite;
        if (sampled>2*errorBound) {
            // Action
            const GeometryContainment::Value side=body.classifyPoint(points[index],0);
            const GeometryContainment::Value farResult=body.classifyPoint(points[index],sampled-2*errorBound);

            // Assert
            EXPECT_TRUE(farResult==side || farResult==GeometryContainment::Indeterminate);
            if (farResult==side) ++definite;
        }
    }
    EXPECT_GE(definite,5);
}

TEST(GeometryTest, SurfaceGridChecksReflectionsShearAndScaleRanges) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d rotation = Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1)
        .withVal(1,0,1).withVal(1,1,0);
    const Matrix4x4d inverseRotation = Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,1)
        .withVal(1,0,-1).withVal(1,1,0);
    const Matrix4x4d shear = Matrix4x4d::identityMatrix().withVal(0,1,0.5).withVal(1,2,-0.3);
    const Matrix4x4d inverseShear = Matrix4x4d::identityMatrix().withVal(0,1,-0.5)
        .withVal(1,2,0.3).withVal(0,2,-0.15);
    const Vector3Dd localPoints[] = {Vector3Dd(), Vector3Dd(0.6,0.2,0.1),
        Vector3Dd(1.2,0.4,0.3), Vector3Dd(-0.8,0.9,0.4), Vector3Dd(0.2,-0.4,1.4)};
    const double scales[] = {0.01,1,100};
    int definite=0;
    for (int mode=0; mode<3; ++mode) {
        const double factor=scales[mode];
        const Matrix4x4d forward=Matrix4x4d().translation(4,-3,2).multiply(rotation).multiply(shear)
            .multiply(Matrix4x4d().scale(-2*factor,factor,0.7*factor));
        const Matrix4x4d inverse=Matrix4x4d().scale(-0.5/factor,1/factor,1/(0.7*factor))
            .multiply(inverseShear).multiply(inverseRotation).multiply(Matrix4x4d().translation(-4,3,-2));
        ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
        // ||A||_F < 3*factor; angular grid half-step sum is pi/180.
        const double errorBound=0.055*factor;
        for (int index=0; index<5; ++index) {
            const Vector3Dd point=forward.multiply(localPoints[index]);
            double sampled=Double::MAX_VALUE;
            for (int latitude=0; latitude<=180; ++latitude) {
                const double theta=Math::PI*latitude/180;
                for (int longitude=0; longitude<360; ++longitude) {
                    const double phi=2*Math::PI*longitude/360;
                    const Vector3Dd unit(Math::sin(theta)*Math::cos(phi),
                        Math::sin(theta)*Math::sin(phi),Math::cos(theta));
                    const double distance=forward.multiply(unit).subtract(point).length();
                    if (distance<sampled) sampled=distance;
                }
            }

            // Action
            const GeometryContainment::Value nearResult=body.classifyPoint(point,sampled+errorBound);

            // Assert
            EXPECT_TRUE(nearResult==GeometryContainment::Boundary || nearResult==GeometryContainment::Indeterminate);
            if (nearResult==GeometryContainment::Boundary) ++definite;
            if (sampled>2*errorBound) {
                const GeometryContainment::Value side=localPoints[index].dotProduct(localPoints[index])<1
                    ? GeometryContainment::Inside : GeometryContainment::Outside;

                // Action
                const GeometryContainment::Value farResult=body.classifyPoint(point,sampled-2*errorBound);

                // Assert
                EXPECT_TRUE(farResult==side || farResult==GeometryContainment::Indeterminate);
                if (farResult==side) ++definite;
            }
        }
    }
    EXPECT_GE(definite,15);
}

TEST(GeometryTest, ShearedEllipsoidObliqueNormalHasWorldDistance) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward = Matrix4x4d::identityMatrix().withVal(0,0,2).withVal(0,1,0.5);
    const Matrix4x4d inverse = Matrix4x4d::identityMatrix().withVal(0,0,0.5).withVal(0,1,-0.25);
    ASSERT_EQ(AffinePlacementStatus::Valid, body.setAffinePlacement(forward, inverse));
    // The transformed point of (0.6, 0.8, 0) has normal proportional to (0.3, 0.65, 0).
    const double length = Math::sqrt(0.3*0.3 + 0.65*0.65);
    const double nx = 0.3 / length, ny = 0.65 / length;

    // Action
    const GeometryContainment::Value outsideWithinTolerance = body.classifyPoint(Vector3Dd(1.6+0.09*nx,0.8+0.09*ny,0),0.1);
    const GeometryContainment::Value insideWithinTolerance = body.classifyPoint(Vector3Dd(1.6-0.09*nx,0.8-0.09*ny,0),0.1);
    const GeometryContainment::Value outside = body.classifyPoint(Vector3Dd(1.6+0.11*nx,0.8+0.11*ny,0),0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary, outsideWithinTolerance);
    EXPECT_EQ(GeometryContainment::Boundary, insideWithinTolerance);
    EXPECT_EQ(GeometryContainment::Outside, outside);
}

TEST(GeometryTest, ExteriorNearBandUsesImprovedSupportingPlane) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward=Matrix4x4d::identityMatrix().withVal(0,0,3).withVal(0,1,0.8);
    const Matrix4x4d inverse=Matrix4x4d::identityMatrix().withVal(0,0,1.0/3).withVal(0,1,-0.8/3);
    ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
    // Transform the unit-sphere point (0.6, 0.8, 0). Convexity makes the
    // outward normal offset its exact distance to the transformed surface.
    const Vector3Dd surface=forward.multiply(Vector3Dd(0.6,0.8,0));
    const Vector3Dd normal(0.2,0.64,0);
    const Vector3Dd unit=normal.multiply(1.0/normal.length());

    // Action
    const GeometryContainment::Value certified = body.classifyPointCertified(surface.add(unit.multiply(0.1001)),0.1);
    const GeometryContainment::Value plain = body.classifyPoint(surface.add(unit.multiply(0.1001)),0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,certified);
    EXPECT_EQ(GeometryContainment::Outside,plain);
}

TEST(GeometryTest, ShearedEllipsoidNormalOffsetsBracketTolerance) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward=Matrix4x4d::identityMatrix().withVal(0,0,3).withVal(0,1,0.8);
    const Matrix4x4d inverse=Matrix4x4d::identityMatrix().withVal(0,0,1.0/3).withVal(0,1,-0.8/3);
    ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
    const Vector3Dd source[] = {Vector3Dd(0.6,0.8,0),Vector3Dd(-0.8,0.6,0),
        Vector3Dd(0,0.6,0.8),Vector3Dd(0.6,0,0.8),Vector3Dd(-0.6,-0.8,0)};
    int definite=0;
    for (int i=0;i<5;++i) {
        const Vector3Dd p=forward.multiply(source[i]);
        const Vector3Dd n(source[i].x()/3,source[i].y()-0.8*source[i].x()/3,source[i].z());
        const Vector3Dd u=n.multiply(1.0/n.length());

        // Action
        // Every outward normal ray of a convex ellipsoid has an exact
        // distance equal to its offset from the chosen surface point.
        const GeometryContainment::Value outside=body.classifyPoint(p.add(u.multiply(0.1001)),0.1);
        const GeometryContainment::Value nearby=body.classifyPoint(p.add(u.multiply(0.0999)),0.1);

        // Assert
        EXPECT_TRUE(outside==GeometryContainment::Outside || outside==GeometryContainment::Indeterminate);
        if (outside==GeometryContainment::Outside) ++definite;
        EXPECT_TRUE(nearby==GeometryContainment::Boundary || nearby==GeometryContainment::Indeterminate);
        if (nearby==GeometryContainment::Boundary) ++definite;
    }
    EXPECT_GE(definite,5);
}

TEST(GeometryTest, RotatedReflectedEllipsoidUsesWorldTolerance) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody ellipsoid;
    ellipsoid.setGeometryReference(&sphere);
    const Matrix4x4d rotation = Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1)
        .withVal(1,0,1).withVal(1,1,0);
    const Matrix4x4d inverseRotation = Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,1)
        .withVal(1,0,-1).withVal(1,1,0);
    const Matrix4x4d forward = rotation.multiply(Matrix4x4d().scale(-3,2,1));
    const Matrix4x4d inverse = Matrix4x4d().scale(-1.0/3,0.5,1).multiply(inverseRotation);
    ASSERT_EQ(AffinePlacementStatus::Valid, ellipsoid.setAffinePlacement(forward, inverse));

    // Action
    const GeometryContainment::Value center = ellipsoid.classifyPoint(Vector3Dd(), 0.1);
    const GeometryContainment::Value nearTheSurface = ellipsoid.classifyPoint(Vector3Dd(0,3.05,0), 0.1);
    const GeometryContainment::Value outside = ellipsoid.classifyPoint(Vector3Dd(0,3.2,0), 0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, center);
    EXPECT_EQ(GeometryContainment::Boundary, nearTheSurface);
    EXPECT_EQ(GeometryContainment::Outside, outside);
}

TEST(GeometryTest, OpenSurfaceDoesNotAcquireFictitiousSolidInterior) {
    // 1. Arrange
    InfinitePlane plane(1,0,0,0);
    const Ray ray = Ray::fromAffine(Vector3Dd(-2,0,0), Vector3Dd(1,0,0));
    RayHit legacy(RayHit::DETAIL_NONE, FALSE);
    GeometryQueryWorkspace workspace;

    // Action
    const BOOLEAN found = plane.doIntersectionFirstHit(ray, &legacy);
    const RayFirstHitStatus::Value surfaceStatus = plane.queryFirstHit(ray, RayCrossingQuery(0,4), &workspace.hitResult());
    const RaySolidQueryStatus::Value solidStatus = plane.classifyRay(ray, RayCrossingQuery(0,4), workspace.solidResult());

    // Assert
    EXPECT_TRUE(found);
    EXPECT_EQ(RayFirstHitStatus::Hit, surfaceStatus);
    EXPECT_EQ(RaySolidQueryStatus::Unsupported, solidStatus);
    EXPECT_TRUE(workspace.solidResult().getInsideSegments().isEmpty());
}

TEST(GeometryTest, SmallSphereNormalIsUnitAndZeroNormalUnavailable) {
    // 1. Arrange
    Sphere sphere(1e-4);
    Ray ray = Ray::fromAffine(Vector3Dd(0,0,3e-4), Vector3Dd(0,0,-1));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL);
    Sphere unit(1);
    Ray center = Ray::fromAffine(Vector3Dd(), Vector3Dd(1,0,0));

    // Action
    const RayFirstHitStatus::Value status = sphere.queryFirstHit(ray, RayCrossingQuery(0,1), &hit);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status);
    EXPECT_NEAR(1, hit.getNormal().z(), 1e-12);
    EXPECT_EQ(((int)(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL)), hit.getAvailableDetailMask());

    // Action
    hit.reset(RayHit::DETAIL_NORMAL);
    unit.doExtraInformation(center, 0, &hit);

    // Assert
    EXPECT_TRUE(hit.isDetailAvailabilityKnown());
    EXPECT_EQ(0, hit.getAvailableDetailMask() & RayHit::DETAIL_NORMAL);
}

VITRAL_TEST_MAIN()
