#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgStructureTest, OrderedBorrowedOperandsAndNestedTreesPreserveIdentity) {
    // 1. Arrange
    SimpleBody first, second;
    first.setGeometry(new Sphere(1));
    second.setGeometry(new Sphere(2));
    second.setPosition(Vector3Dd(4,0,0));
    CsgBodyOperand firstOperand(first), secondOperand(second);
    CsgTree difference(CsgOperation::DIFFERENCE);

    // Action
    Matrix4x4d forward, inverse;
    const BOOLEAN firstAdded = difference.addOperand(firstOperand);
    const BOOLEAN secondAdded = difference.addOperand(secondOperand);
    const AffinePlacementStatus::Value placementStatus = difference.getOperand(1)->queryAffinePlacement(forward,inverse);

    // Assert
    ASSERT_TRUE(firstAdded);
    ASSERT_TRUE(secondAdded);
    EXPECT_EQ(CsgOperation::DIFFERENCE,difference.getOperation());
    ASSERT_EQ(2,difference.getOperandCount());
    EXPECT_EQ(first.getGeometry(),difference.getOperand(0)->getGeometry());
    EXPECT_EQ(second.getGeometry(),difference.getOperand(1)->getGeometry());
    EXPECT_EQ(NULL,difference.getOperand(0)->getChildExpression());
    EXPECT_DOUBLE_EQ(4,difference.getOperand(1)->getAffinePlacement().multiply(Vector3Dd()).x());
    ASSERT_EQ(AffinePlacementStatus::Valid,placementStatus);
    EXPECT_DOUBLE_EQ(-4,inverse.multiply(Vector3Dd()).x());

    // Action
    second.setPosition(Vector3Dd(7,0,0));
    const BOOLEAN addedToItself = difference.addOperand(difference);

    // Assert
    EXPECT_DOUBLE_EQ(7,difference.getOperand(1)->getAffinePlacement().multiply(Vector3Dd()).x());
    EXPECT_EQ(NULL,difference.getOperand(-1));
    EXPECT_EQ(NULL,difference.getOperand(2));
    EXPECT_FALSE(addedToItself);

    // Action
    CsgTree root(CsgOperation::UNION);
    const BOOLEAN rootAdded = root.addOperand(difference);
    const BOOLEAN cycleAdded = difference.addOperand(root);

    // Assert
    ASSERT_TRUE(rootAdded);
    EXPECT_EQ(&difference,root.getOperand(0)->getChildExpression());
    EXPECT_EQ(NULL,root.getOperand(0)->getGeometry());
    EXPECT_EQ(CsgOperation::DIFFERENCE,root.getOperand(0)->getChildExpression()->getOperation());
    EXPECT_FALSE(cycleAdded);
    EXPECT_EQ(2,difference.getOperandCount());
}

VITRAL_TEST_MAIN()
