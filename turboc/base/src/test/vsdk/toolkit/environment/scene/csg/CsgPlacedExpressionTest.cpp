#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointWitness.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgPlacedExpressionTest, PreservesWorldToleranceUnderShearAndReflection) {
    // 1. Arrange
    SimpleBody sphere;
    sphere.setGeometry(new Sphere(1));
    CsgBodyOperand leaf(sphere);
    CsgTree child(CsgOperation::UNION);
    ASSERT_TRUE(child.addOperand(leaf));
    CsgPlacedExpression placed(child);
    const Matrix4x4d shear=Matrix4x4d::identityMatrix().withVal(0,1,0.5);
    const Matrix4x4d unshear=Matrix4x4d::identityMatrix().withVal(0,1,-0.5);
    const Matrix4x4d forward=Matrix4x4d().translation(4,-1,2).multiply(shear).multiply(Matrix4x4d().scale(-2,1,0.5));
    const Matrix4x4d inverse=Matrix4x4d().scale(-0.5,1,2).multiply(unshear).multiply(Matrix4x4d().translation(-4,1,-2));
    ASSERT_EQ(AffinePlacementStatus::Valid,placed.setAffinePlacement(forward,inverse));
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(placed));

    // Action
    const GeometryContainment::Value center = CsgPointClassification::classify(root,forward.multiply(Vector3Dd()),0.05);
    const GeometryContainment::Value centerWithoutTolerance = CsgPointClassification::classify(root,forward.multiply(Vector3Dd()),0);
    const GeometryContainment::Value outside = CsgPointClassification::classify(root,forward.multiply(Vector3Dd(2,0,0)),0.05);
    const GeometryContainment::Value outsideWithoutTolerance = CsgPointClassification::classify(root,forward.multiply(Vector3Dd(2,0,0)),0);
    const GeometryContainment::Value surfaceWithoutTolerance = CsgPointClassification::classify(root,forward.multiply(Vector3Dd(1,0,0)),0);
    const GeometryContainment::Value surface = CsgPointClassification::classify(root,forward.multiply(Vector3Dd(1.01,0,0)),0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,center);
    EXPECT_EQ(GeometryContainment::Inside,centerWithoutTolerance);
    EXPECT_EQ(GeometryContainment::Outside,outside);
    EXPECT_EQ(GeometryContainment::Outside,outsideWithoutTolerance);
    EXPECT_EQ(GeometryContainment::Indeterminate,surfaceWithoutTolerance);
    EXPECT_EQ(GeometryContainment::Boundary,surface);

    // Action
    const AffinePlacementStatus::Value rejected = placed.setAffinePlacement(Matrix4x4d().scale(0,1,1),Matrix4x4d());
    const GeometryContainment::Value centerAfterRejection = CsgPointClassification::classify(root,forward.multiply(Vector3Dd()),0.05);
    const BOOLEAN cycleAdded = child.addOperand(placed);

    // Assert
    EXPECT_EQ(AffinePlacementStatus::Invalid,rejected);
    EXPECT_EQ(GeometryContainment::Inside,centerAfterRejection);
    EXPECT_FALSE(cycleAdded);
}

TEST(CsgPlacedExpressionTest, NestedDifferenceUsesOrderedOrientation) {
    // 1. Arrange
    SimpleBody big, small;
    big.setGeometry(new Sphere(2));
    small.setGeometry(new Sphere(1));
    CsgBodyOperand a(big), b(small);
    CsgTree difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(difference.addOperand(a));
    ASSERT_TRUE(difference.addOperand(b));
    CsgPlacedExpression placed(difference);
    const Matrix4x4d forward=Matrix4x4d().translation(10,0,0).multiply(Matrix4x4d().scale(2,1,1));
    const Matrix4x4d inverse=Matrix4x4d().scale(0.5,1,1).multiply(Matrix4x4d().translation(-10,0,0));
    ASSERT_EQ(AffinePlacementStatus::Valid,placed.setAffinePlacement(forward,inverse));
    CsgTree root(CsgOperation::INTERSECTION);
    ASSERT_TRUE(root.addOperand(placed));

    // Action
    const GeometryContainment::Value hole = CsgPointClassification::classify(root,Vector3Dd(10,0,0),0.05);
    const GeometryContainment::Value solid = CsgPointClassification::classify(root,Vector3Dd(13,0,0),0.05);
    const GeometryContainment::Value outside = CsgPointClassification::classify(root,Vector3Dd(15,0,0),0.05);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,hole);
    EXPECT_EQ(GeometryContainment::Inside,solid);
    EXPECT_EQ(GeometryContainment::Outside,outside);
}

TEST(CsgPlacedExpressionTest, TraversesMultiplePlacementsAndRetainsWitnessPath) {
    // 1. Arrange
    SimpleBody sphere;
    sphere.setGeometry(new Sphere(1));
    CsgBodyOperand leaf(sphere);
    CsgTree inner(CsgOperation::UNION);
    ASSERT_TRUE(inner.addOperand(leaf));
    CsgPlacedExpression first(inner);
    ASSERT_EQ(AffinePlacementStatus::Valid,first.setAffinePlacement(
        Matrix4x4d().translation(2,0,0),Matrix4x4d().translation(-2,0,0)));
    CsgTree middle(CsgOperation::UNION);
    ASSERT_TRUE(middle.addOperand(first));
    CsgPlacedExpression second(middle);
    ASSERT_EQ(AffinePlacementStatus::Valid,second.setAffinePlacement(
        Matrix4x4d().scale(-2,1,1),Matrix4x4d().scale(-0.5,1,1)));
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(second));
    CsgPointWitness witness;

    // Action
    const GeometryContainment::Value inside = CsgPointClassification::classifyWithWitness(root,Vector3Dd(-4,0,0),0.1,witness);
    const GeometryContainment::Value outside = CsgPointClassification::classify(root,Vector3Dd(2,0,0),0.1);
    const GeometryContainment::Value surface = CsgPointClassification::classify(root,Vector3Dd(-6.01,0,0),0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,inside);
    ASSERT_EQ(3,witness.getLength());
    EXPECT_EQ(&second,witness.getOperand(0));
    EXPECT_EQ(&first,witness.getOperand(1));
    EXPECT_EQ(&leaf,witness.getOperand(2));
    EXPECT_EQ(GeometryContainment::Outside,outside);
    EXPECT_EQ(GeometryContainment::Boundary,surface);
}

TEST(CsgPlacedExpressionTest, RotatedBoundaryKeepsItsWitness) {
    // 1. Arrange
    SimpleBody sphere;
    sphere.setGeometry(new Sphere(1));
    CsgBodyOperand leaf(sphere);
    CsgTree child(CsgOperation::UNION);
    ASSERT_TRUE(child.addOperand(leaf));
    CsgPlacedExpression placed(child);
    const Matrix4x4d rotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1)
        .withVal(1,0,1).withVal(1,1,0);
    const Matrix4x4d inverseRotation=rotation.transpose();
    const Matrix4x4d forward=Matrix4x4d().translation(2,3,0).multiply(rotation).multiply(Matrix4x4d().scale(2,1,1));
    const Matrix4x4d inverse=Matrix4x4d().scale(0.5,1,1).multiply(inverseRotation).multiply(Matrix4x4d().translation(-2,-3,0));
    ASSERT_EQ(AffinePlacementStatus::Valid,placed.setAffinePlacement(forward,inverse));
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(placed));
    CsgPointWitness witness;

    // Action
    const GeometryContainment::Value surface = CsgPointClassification::classifyWithWitness(
        root,forward.multiply(Vector3Dd(1,0,0)),0.1,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,surface);
    ASSERT_EQ(2,witness.getLength());
    EXPECT_EQ(&placed,witness.getOperand(0));
    EXPECT_EQ(&leaf,witness.getOperand(1));
    EXPECT_FALSE(witness.isReversed());
}

TEST(CsgPlacedExpressionTest, InnerProbeDoesNotHideErrors) {
    // 1. Arrange
    CsgTestOperand invalid(GeometryContainment::Indeterminate,GeometryContainment::InvalidInput,0.08);
    CsgTestOperand unsupported(GeometryContainment::Indeterminate,GeometryContainment::Unsupported,0.08);
    CsgTree invalidChild(CsgOperation::UNION), unsupportedChild(CsgOperation::UNION);
    ASSERT_TRUE(invalidChild.addOperand(invalid));
    ASSERT_TRUE(unsupportedChild.addOperand(unsupported));
    CsgPlacedExpression placedInvalid(invalidChild), placedUnsupported(unsupportedChild);
    const Matrix4x4d forward=Matrix4x4d().scale(2,1,1), inverse=Matrix4x4d().scale(0.5,1,1);
    ASSERT_EQ(AffinePlacementStatus::Valid,placedInvalid.setAffinePlacement(forward,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,placedUnsupported.setAffinePlacement(forward,inverse));
    CsgTree rootInvalid(CsgOperation::UNION), rootUnsupported(CsgOperation::UNION);
    ASSERT_TRUE(rootInvalid.addOperand(placedInvalid));
    ASSERT_TRUE(rootUnsupported.addOperand(placedUnsupported));

    // Action
    const GeometryContainment::Value invalidResult = CsgPointClassification::classify(rootInvalid,Vector3Dd(),0.1);
    const GeometryContainment::Value unsupportedResult = CsgPointClassification::classify(rootUnsupported,Vector3Dd(),0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::InvalidInput,invalidResult);
    EXPECT_EQ(GeometryContainment::Unsupported,unsupportedResult);
}

VITRAL_TEST_MAIN()
