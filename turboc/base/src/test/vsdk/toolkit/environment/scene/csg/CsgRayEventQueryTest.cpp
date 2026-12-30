#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayEventBatch.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayEventQuery.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeafBatch.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeafQuery.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgRayEventQueryTest, GroupsExactTiesWithoutMergingNearbyEvents) {
    // 1. Arrange
    SimpleBody same, shifted;
    same.setGeometry(new Sphere(1));
    shifted.setGeometry(new Sphere(1));
    shifted.setPosition(Vector3Dd(0.000001,0,0));
    CsgBodyOperand a(same), alias(same), b(shifted);
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(a));
    ASSERT_TRUE(root.addOperand(alias));
    ASSERT_TRUE(root.addOperand(b));
    CsgRayLeafBatch leaves;
    CsgRayEventBatch groups;
    ASSERT_EQ(RaySolidQueryStatus::Supported,CsgRayLeafQuery::query(root,
        Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0)),RayCrossingQuery(0,10),leaves));

    // Action
    const RaySolidQueryStatus::Value grouped = CsgRayEventQuery::group(leaves,groups);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported,grouped);
    ASSERT_EQ(4,groups.size());
    EXPECT_DOUBLE_EQ(2,groups.get(0)->getT());
    EXPECT_DOUBLE_EQ(4,groups.get(2)->getT());
    ASSERT_EQ(2,groups.get(0)->size());
    ASSERT_EQ(2,groups.get(2)->size());
    EXPECT_EQ(0,groups.get(0)->get(0)->getLeafIndex());
    EXPECT_EQ(0,groups.get(0)->get(0)->getBoundaryIndex());
    EXPECT_EQ(1,groups.get(0)->get(1)->getLeafIndex());
    EXPECT_EQ(0,groups.get(0)->get(1)->getBoundaryIndex());
    EXPECT_EQ(2,groups.get(1)->get(0)->getLeafIndex());
    EXPECT_GT(groups.get(1)->getT(),groups.get(0)->getT());
    EXPECT_GT(groups.get(3)->getT(),groups.get(2)->getT());

    // Action
    leaves.get(2)->getClassification().getInsideSegments().clear();
    const RaySolidQueryStatus::Value regrouped = CsgRayEventQuery::group(leaves,groups);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate,regrouped);
    EXPECT_EQ(0,groups.size());
}

TEST(CsgRayEventQueryTest, EmptyLeafBoundariesProduceEmptyEventBatch) {
    // 1. Arrange
    SimpleBody solid;
    solid.setGeometry(new Sphere(1));
    CsgBodyOperand operand(solid);
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(operand));
    CsgRayLeafBatch leaves;
    CsgRayEventBatch groups;
    ASSERT_EQ(RaySolidQueryStatus::Supported,CsgRayLeafQuery::query(root,
        Ray::fromAffine(Vector3Dd(0,0,0),Vector3Dd(1,0,0)),RayCrossingQuery(0,0.5),leaves));
    ASSERT_EQ(1,leaves.size());
    ASSERT_TRUE(leaves.get(0)->getClassification().getInsideSegments().get(0));

    // Action
    const RaySolidQueryStatus::Value grouped = CsgRayEventQuery::group(leaves,groups);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported,grouped);
    EXPECT_EQ(0,groups.size());
}

VITRAL_TEST_MAIN()
