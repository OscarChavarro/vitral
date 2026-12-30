#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBinHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocals.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

static void addUnitBox(ArrayList<AxisAlignedBoundingBox> &boxes,
    ArrayList<int> &ids, double x, int id)
{
    boxes.add(AxisAlignedBoundingBox(Vector3Dd(x, -0.5, -0.5), Vector3Dd(x + 1, 0.5, 0.5)));
    ids.add(id);
}

TEST(AabbBinHierarchyTest, BinsFollowCentroidOrderAlongTheWidestAxis) {
    // 1. Arrange
    ArrayList<AxisAlignedBoundingBox> boxes;
    ArrayList<int> ids;
    // Twenty boxes on the x axis given in reverse order, ids 100..119.
    for (int i = 0; i < 20; i++) addUnitBox(boxes, ids, 3.0 * (19 - i), 100 + i);
    AabbBinHierarchy hierarchy;

    // Action
    hierarchy.build(boxes, ids);

    // Assert
    EXPECT_EQ(4, hierarchy.getBinCount());
    EXPECT_EQ(20, hierarchy.getMemberCount());
    EXPECT_DOUBLE_EQ(0.0, hierarchy.getBinBounds(0).getMin().x());
    EXPECT_DOUBLE_EQ(13.0, hierarchy.getBinBounds(0).getMax().x());
    EXPECT_DOUBLE_EQ(57.0 + 1.0, hierarchy.getBinBounds(3).getMax().x());
}

TEST(AabbBinHierarchyTest, QueriesListEveryCrossedPrimitiveAndNoOther) {
    // 1. Arrange
    int i;
    ArrayList<AxisAlignedBoundingBox> boxes;
    ArrayList<int> ids;
    for (i = 0; i < 20; i++) addUnitBox(boxes, ids, 3.0 * i, i);
    AabbBinHierarchy hierarchy;
    hierarchy.build(boxes, ids);
    // A vertical ray through the box at x in [9, 10] crosses only id 3.
    Ray vertical(Vector3Dd(9.5, 5, 0), Vector3Dd(0, -1, 0));
    // A ray along the row crosses all of them, in bin and member order.
    Ray along(Vector3Dd(-5, 0, 0), Vector3Dd(1, 0, 0));
    Ray away(Vector3Dd(-5, 0, 0), Vector3Dd(-1, 0, 0));
    int verticalIds[32];
    int alongIds[32];
    int otherIds[32];

    // Action
    const int verticalCount = hierarchy.gatherCandidates(vertical,
        RaySlabReciprocals(vertical.getDirection()), verticalIds, 32);
    const int alongCount = hierarchy.gatherCandidates(along,
        RaySlabReciprocals(along.getDirection()), alongIds, 32);
    const int overflowedCount = hierarchy.gatherCandidates(along,
        RaySlabReciprocals(along.getDirection()), otherIds, 5);
    const int awayCount = hierarchy.gatherCandidates(away,
        RaySlabReciprocals(away.getDirection()), otherIds, 32);

    // Assert
    ASSERT_EQ(1, verticalCount);
    EXPECT_EQ(3, verticalIds[0]);
    ASSERT_EQ(20, alongCount);
    for (i = 0; i < 20; i++) EXPECT_EQ(i, alongIds[i]);
    EXPECT_EQ(-1, overflowedCount);
    EXPECT_EQ(0, awayCount);
}

TEST(AabbBinHierarchyTest, EmptyHierarchyHasNoCandidates) {
    // 1. Arrange
    Ray along(Vector3Dd(-5, 0, 0), Vector3Dd(1, 0, 0));
    AabbBinHierarchy empty;
    empty.build(ArrayList<AxisAlignedBoundingBox>(), ArrayList<int>());
    int out[32];

    // Action
    const int count = empty.gatherCandidates(along, RaySlabReciprocals(along.getDirection()), out, 32);

    // Assert
    EXPECT_EQ(0, empty.getBinCount());
    EXPECT_EQ(0, count);
}

VITRAL_TEST_MAIN()
