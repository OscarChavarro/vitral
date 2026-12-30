#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingKind.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/AffinePlacement.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(AffinePlacementTest, ValidatesPairsAndRejectsInvalidOrInconsistentMatrices) {
    // 1. Arrange
    const Matrix4x4d forward=Matrix4x4d().translation(3,-2,1).multiply(
        Matrix4x4d::identityMatrix().withVal(0,1,0.5));
    const Matrix4x4d inverse=Matrix4x4d::identityMatrix().withVal(0,1,-0.5).multiply(
        Matrix4x4d().translation(-3,2,-1));

    // Action
    const AffinePlacementStatus::Value valid = AffinePlacement::validate(forward,inverse);
    const AffinePlacementStatus::Value singular = AffinePlacement::validate(
        Matrix4x4d().scale(0,1,1),Matrix4x4d());
    const AffinePlacementStatus::Value mismatched = AffinePlacement::validate(forward,Matrix4x4d());
    const AffinePlacementStatus::Value underflowed = AffinePlacement::validate(
        Matrix4x4d().scale(1e-200,1e-200,1),Matrix4x4d().scale(1e200,1e200,1));
    const AffinePlacementStatus::Value projective = AffinePlacement::validate(
        forward.withVal(3,0,1),inverse);
    const AffinePlacementStatus::Value infinite = AffinePlacement::validate(
        forward.withVal(0,0,Double::POSITIVE_INFINITY),inverse);

    // Assert
    EXPECT_EQ(AffinePlacementStatus::Valid,valid);
    EXPECT_EQ(AffinePlacementStatus::Invalid,singular);
    EXPECT_EQ(AffinePlacementStatus::Indeterminate,mismatched);
    EXPECT_EQ(AffinePlacementStatus::Indeterminate,underflowed);
    EXPECT_EQ(AffinePlacementStatus::Invalid,projective);
    EXPECT_EQ(AffinePlacementStatus::Invalid,infinite);
}

TEST(AffinePlacementTest, SceneCrossingsKeepParametersAndInstanceProvenance) {
    // 1. Arrange
    SimpleBody body;
    Sphere* sphere=new Sphere(1);
    body.setGeometry(sphere);
    body.setPosition(Vector3Dd(3,0,0));
    body.setScale(Vector3Dd(-2,1,1));
    const Ray ray=Ray::fromAffine(Vector3Dd(-1,0,0),Vector3Dd(2,0,0));
    RayCrossingTestCollector result;

    // Action
    const RayCrossingSupport::Value support = body.emitRayCrossings(ray,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported,support);
    ASSERT_EQ(2,result.roots.size());
    EXPECT_DOUBLE_EQ(1,result.roots.get(0));
    EXPECT_DOUBLE_EQ(3,result.roots.get(1));
    EXPECT_EQ(sphere,result.geometries.get(0));
    EXPECT_EQ(1,result.instanceCounts.get(0));
    EXPECT_EQ(RayCrossingKind::Entering,result.kinds.get(0));
    EXPECT_EQ(RayCrossingKind::Leaving,result.kinds.get(1));
}

TEST(AffinePlacementTest, ExplicitShearDrivesQueriesRenderingAndEditing) {
    // 1. Arrange
    SimpleBody body;
    Sphere* sphere=new Sphere(1);
    body.setGeometry(sphere);
    const Matrix4x4d forward=Matrix4x4d().translation(3,0,0).multiply(
        Matrix4x4d::identityMatrix().withVal(0,1,0.5)).multiply(Matrix4x4d().scale(2,1,1));
    const Matrix4x4d inverse=Matrix4x4d().scale(0.5,1,1).multiply(
        Matrix4x4d::identityMatrix().withVal(0,1,-0.5)).multiply(Matrix4x4d().translation(-3,0,0));
    const Ray ray=Ray::fromAffine(forward.multiply(Vector3Dd(-3,0,0)),
        forward.withoutTranslation().multiply(Vector3Dd(1,0,0)));
    RaySolidClassification classification;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, TRUE);

    // Action
    const AffinePlacementStatus::Value placed = body.setAffinePlacement(forward,inverse);
    const RaySolidQueryStatus::Value classified = body.classifyRay(ray,RayCrossingQuery(0,10),classification);
    const BOOLEAN hitFound = body.doIntersectionFirstHit(ray,&hit);
    const GeometryContainment::Value exactCenter = body.classifyPoint(forward.multiply(Vector3Dd()),0);
    const GeometryContainment::Value tolerantCenter = body.classifyPoint(forward.multiply(Vector3Dd()),0.1);

    // Assert
    ASSERT_EQ(AffinePlacementStatus::Valid,placed);
    EXPECT_FALSE(body.supportsDecomposedPlacement());
    ASSERT_EQ(RaySolidQueryStatus::Supported,classified);
    ASSERT_EQ(2,classification.getBoundaries().size());
    EXPECT_NEAR(2,classification.getBoundaries().get(0).getT(),1e-12);
    ASSERT_TRUE(hitFound);
    ASSERT_NE(NULL,hit.getRay());
    EXPECT_NEAR(2,hit.getRay()->getT(),1e-12);
    EXPECT_NEAR(1,hit.getPoint().x(),1e-12);
    EXPECT_NEAR(-0.8944271909999159,hit.getNormal().x(),1e-12);
    EXPECT_NEAR(0.4472135954999579,hit.getNormal().y(),1e-12);
    EXPECT_EQ(GeometryContainment::Inside,exactCenter);
    EXPECT_EQ(GeometryContainment::Inside,tolerantCenter);

    // Action
    const Matrix4x4d before=body.getAffinePlacement();
    const AffinePlacementStatus::Value rejected = body.setAffinePlacement(Matrix4x4d().scale(0,1,1),Matrix4x4d());

    // Assert
    EXPECT_EQ(AffinePlacementStatus::Invalid,rejected);
    EXPECT_TRUE(body.getAffinePlacement().epsilonEquals(before,0));

    // Action
    body.setPosition(Vector3Dd(5,1,0));
    Matrix4x4d moved, movedInverse;
    const AffinePlacementStatus::Value queried = body.queryAffinePlacement(moved,movedInverse);

    // Assert
    ASSERT_EQ(AffinePlacementStatus::Valid,queried);
    EXPECT_NEAR(5,moved.multiply(Vector3Dd()).x(),1e-12);
    EXPECT_NEAR(0,movedInverse.multiply(Vector3Dd(5,1,0)).length(),1e-12);

    // Action
    body.resetAffinePlacement();

    // Assert
    EXPECT_TRUE(body.supportsDecomposedPlacement());
    EXPECT_TRUE(body.getAffinePlacement().epsilonEquals(Matrix4x4d(),0));
}

VITRAL_TEST_MAIN()
