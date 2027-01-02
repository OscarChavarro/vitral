#include <gtest/gtest.h>

#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.h"
#include "vsdk/toolkit/render/BinarySpacePartitionTreeSource.h"
#include "vsdk/toolkit/render/BinaryTreeLayout.h"

/*
C++ counterpart of Java's `BinaryTreeSourceTest`.
*/
namespace {

AxisAlignedBoundingBox box()
{
    return AxisAlignedBoundingBox(Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1));
}

/// The node 0 has the leaf 1 in front and the node 1 behind, whose two children are the leaf 0
/// BORROW: `tree`: valid during the call; never deleted here.
void fillPartition(BinarySpacePartitionTree *tree)
{
    tree->addPlane(InfinitePlane(Vector3Dd(1, 0, 0), Vector3Dd(0, 0, 0)));
    tree->addLeaf(box());
    tree->addLeaf(box());
    tree->addNode(0, BinarySpacePartitionElement::ofLeaf(1), BinarySpacePartitionElement::ofNode(1), box());
    tree->addNode(0, BinarySpacePartitionElement::ofLeaf(0), BinarySpacePartitionElement::ofLeaf(0), box());
    tree->finish();
}

/// The node 0 has itself and a node that does not exist; the node 1, no element
class DamagedSource final : public BinaryTreeSource {
  public:
    int getNodeCount() const override { return 2; }

    BinarySpacePartitionElement getRoot() const override { return BinarySpacePartitionElement::ofNode(1); }

    BinarySpacePartitionElement getChild(int node, int side) const override
    {
        if ( node == 1 ) {
            return side == 0 ? BinarySpacePartitionElement::ofNode(0) : BinarySpacePartitionElement();
        }
        return BinarySpacePartitionElement::ofNode(side == 0 ? 0 : 7);
    }
};

}

TEST(BinaryTreeSourceTest, given_aPartition_when_laidOut_then_theFrontIsAtTheRight)
{
    BinarySpacePartitionTree partition;
    fillPartition(&partition);
    const BinaryTreeLayout layout{BinarySpacePartitionTreeSource(partition)};

    const int front = layout.getChildBox(0, 0);
    const int back = layout.getChildBox(0, 1);
    EXPECT_TRUE(layout.isLeaf(front));
    EXPECT_EQ(layout.getElement(front), 1);
    EXPECT_EQ(layout.getBoxOfNode(1), back);
    EXPECT_GT(layout.getX(front), layout.getX(back));
}

TEST(BinaryTreeSourceTest, given_aSharedLeaf_when_laidOut_then_itHasABoxUnderEachNode)
{
    BinarySpacePartitionTree partition;
    fillPartition(&partition);
    const BinaryTreeLayout layout{BinarySpacePartitionTreeSource(partition)};

    ASSERT_EQ(layout.getNumberOfBoxes(), 5);
    EXPECT_EQ(layout.getElement(3), 0);
    EXPECT_EQ(layout.getElement(4), 0);
    EXPECT_EQ(layout.getBoxOfLeaf(0), 3);
}

TEST(BinaryTreeSourceTest, given_aBranch_when_laidOut_then_itsTopIsTheRoot)
{
    BinarySpacePartitionTree partition;
    fillPartition(&partition);
    const BinaryTreeLayout layout{
        BinarySpacePartitionTreeSource(partition, BinarySpacePartitionElement::ofNode(1))};

    EXPECT_EQ(layout.getNumberOfBoxes(), 3);
    EXPECT_EQ(layout.getElement(0), 1);
    EXPECT_EQ(layout.getBoxOfNode(0), BinaryTreeLayout::NO_BOX);
}

TEST(BinaryTreeSourceTest, given_aPartitionOfOneLeaf_when_laidOut_then_itIsOneBox)
{
    BinarySpacePartitionTree tree;
    tree.addLeaf(box());
    tree.finish();

    const BinaryTreeLayout layout{BinarySpacePartitionTreeSource(tree)};

    ASSERT_EQ(layout.getNumberOfBoxes(), 1);
    EXPECT_TRUE(layout.isLeaf(0));
}

TEST(BinaryTreeSourceTest, given_aDamagedTree_when_laidOut_then_whatDoesNotExistIsLeftOut)
{
    const BinaryTreeLayout layout{DamagedSource()};

    ASSERT_EQ(layout.getNumberOfBoxes(), 2);
    EXPECT_EQ(layout.getChildBox(1, 0), BinaryTreeLayout::NO_BOX);
    EXPECT_EQ(layout.getChildBox(1, 1), BinaryTreeLayout::NO_BOX);
}
