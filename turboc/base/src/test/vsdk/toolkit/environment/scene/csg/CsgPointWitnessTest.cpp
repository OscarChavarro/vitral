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
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgPointWitnessTest, RecordsDecisivePathAndDifferenceOrientation) {
    // 1. Arrange
    SimpleBody outer, inner;
    outer.setGeometry(new Sphere(2));
    inner.setGeometry(new Sphere(1));
    CsgBodyOperand a(outer), b(inner);
    CsgTree difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(difference.addOperand(a));
    ASSERT_TRUE(difference.addOperand(b));
    CsgPlacedExpression placed(difference);
    const Matrix4x4d forward=Matrix4x4d().translation(3,0,0);
    ASSERT_EQ(AffinePlacementStatus::Valid,placed.setAffinePlacement(forward,Matrix4x4d().translation(-3,0,0)));
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(placed));
    CsgPointWitness witness;

    // Action
    const GeometryContainment::Value outside = CsgPointClassification::classifyWithWitness(root,Vector3Dd(3,0,0),0.1,witness);

    // Assert
    ASSERT_EQ(GeometryContainment::Outside,outside);
    ASSERT_EQ(2,witness.getLength());
    EXPECT_EQ(&placed,witness.getOperand(0));
    EXPECT_EQ(&b,witness.getOperand(1));
    EXPECT_TRUE(witness.isReversed());
    EXPECT_EQ(NULL,witness.getOperand(-1));
    EXPECT_EQ(NULL,witness.getOperand(2));

    // Action
    // Inside a difference requires both operands, so a single-leaf proof is unavailable.
    const GeometryContainment::Value inside = CsgPointClassification::classifyWithWitness(root,Vector3Dd(4.5,0,0),0.05,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,inside);
    EXPECT_FALSE(witness.isAvailable());
    EXPECT_FALSE(witness.isReversed());

    // Action
    const GeometryContainment::Value invalid = CsgPointClassification::classifyWithWitness(root,Vector3Dd(),-1,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::InvalidInput,invalid);
    EXPECT_FALSE(witness.isAvailable());
}

TEST(CsgPointWitnessTest, CertifiesOnlyExposedBoundaries) {
    // 1. Arrange
    SimpleBody outer, inner, distant;
    outer.setGeometry(new Sphere(2));
    inner.setGeometry(new Sphere(1));
    distant.setGeometry(new Sphere(1));
    distant.setPosition(Vector3Dd(10,0,0));
    CsgBodyOperand a(outer), b(inner), c(distant);
    CsgTree united(CsgOperation::UNION), intersected(CsgOperation::INTERSECTION), difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(united.addOperand(a));
    ASSERT_TRUE(united.addOperand(c));
    ASSERT_TRUE(intersected.addOperand(a));
    ASSERT_TRUE(intersected.addOperand(b));
    ASSERT_TRUE(difference.addOperand(a));
    ASSERT_TRUE(difference.addOperand(b));
    CsgTree coincident(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(coincident.addOperand(b));
    ASSERT_TRUE(coincident.addOperand(b));
    CsgPointWitness witness;

    // Action
    const GeometryContainment::Value unitedLocation = CsgPointClassification::classifyWithWitness(united,Vector3Dd(2,0,0),0.01,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,unitedLocation);
    ASSERT_EQ(1,witness.getLength());
    EXPECT_EQ(&a,witness.getOperand(0));
    EXPECT_FALSE(witness.isReversed());

    // Action
    const GeometryContainment::Value intersectedLocation = CsgPointClassification::classifyWithWitness(intersected,Vector3Dd(1,0,0),0.01,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,intersectedLocation);
    ASSERT_EQ(1,witness.getLength());
    EXPECT_EQ(&b,witness.getOperand(0));
    EXPECT_FALSE(witness.isReversed());

    // Action
    const GeometryContainment::Value differenceLocation = CsgPointClassification::classifyWithWitness(difference,Vector3Dd(1,0,0),0.01,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,differenceLocation);
    ASSERT_EQ(1,witness.getLength());
    EXPECT_EQ(&b,witness.getOperand(0));
    EXPECT_TRUE(witness.isReversed());

    // Action
    CsgBodyOperand repeatedInner(inner);
    const BOOLEAN added = difference.addOperand(repeatedInner);
    const GeometryContainment::Value repeatedLocation = CsgPointClassification::classifyWithWitness(difference,Vector3Dd(1,0,0),0.01,witness);

    // Assert
    ASSERT_TRUE(added);
    EXPECT_EQ(GeometryContainment::Boundary,repeatedLocation);
    ASSERT_EQ(1,witness.getLength());
    EXPECT_EQ(&b,witness.getOperand(0));
    EXPECT_TRUE(witness.isReversed());

    // Action
    const GeometryContainment::Value coincidentLocation = CsgPointClassification::classifyWithWitness(coincident,Vector3Dd(1,0,0),0.01,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,coincidentLocation);
    EXPECT_FALSE(witness.isAvailable());
}

VITRAL_TEST_MAIN()
