#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgTreeTest, OperationEditsAreStructureEdits) {
    // 1. Arrange
    CsgTree tree(CsgOperation::UNION);
    long long before = 0, after = 0;
    ASSERT_TRUE(tree.queryStructureVersion(before));

    // Action
    tree.setOperation(CsgOperation::INTERSECTION);
    const BOOLEAN queried = tree.queryStructureVersion(after);

    // Assert
    ASSERT_TRUE(queried);
    EXPECT_EQ(CsgOperation::INTERSECTION, tree.getOperation());
    EXPECT_NE(before, after);
}

VITRAL_TEST_MAIN()
