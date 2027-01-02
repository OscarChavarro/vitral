#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.h"
#include "vsdk/toolkit/render/BinarySpacePartitionTreeSource.h"
#include "vsdk/toolkit/render/BinaryTreeLayout.h"

/*
C++ counterpart of Java's `BinaryTreeSourceTest`.
*/
static AxisAlignedBoundingBox unitBox()
{
    return AxisAlignedBoundingBox(Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1));
}

/// The node 0 has the leaf 1 in front and the node 1 behind, whose two children are the leaf 0
static void buildPartition(BinarySpacePartitionTree &tree)
{
    tree.addPlane(InfinitePlane(Vector3Dd(1, 0, 0), Vector3Dd(0, 0, 0)));
    tree.addLeaf(unitBox());
    tree.addLeaf(unitBox());
    tree.addNode(0, BinarySpacePartitionElement::ofLeaf(1), BinarySpacePartitionElement::ofNode(1), unitBox());
    tree.addNode(0, BinarySpacePartitionElement::ofLeaf(0), BinarySpacePartitionElement::ofLeaf(0), unitBox());
    tree.finish();
}

/// The node 0 has itself and a node that does not exist; the node 1, no element
class DamagedTreeSource : public BinaryTreeSource
{
  public:
    virtual int getNodeCount() const
    {
        return 2;
    }

    virtual BinarySpacePartitionElement getRoot() const
    {
        return BinarySpacePartitionElement::ofNode(1);
    }

    virtual BinarySpacePartitionElement getChild(int node, int side) const
    {
        if (node == 1)
        {
            if (side == 0)
            {
                return BinarySpacePartitionElement::ofNode(0);
            }
            return BinarySpacePartitionElement();
        }
        return BinarySpacePartitionElement::ofNode(side == 0 ? 0 : 7);
    }
};

TEST(BinaryTreeSourceTest, given_aPartition_when_laidOut_then_theFrontIsAtTheRight)
{
    BinarySpacePartitionTree tree;
    buildPartition(tree);
    const BinarySpacePartitionTreeSource source(tree);
    const BinaryTreeLayout layout(source);

    const long front = layout.getChildBox(0, 0);
    const long back = layout.getChildBox(0, 1);
    EXPECT_TRUE(layout.isLeaf(front));
    EXPECT_EQ(layout.getElement(front), 1);
    EXPECT_EQ(layout.getBoxOfNode(1), back);
    EXPECT_GT(layout.getX(front), layout.getX(back));
}

TEST(BinaryTreeSourceTest, given_aSharedLeaf_when_laidOut_then_itHasABoxUnderEachNode)
{
    BinarySpacePartitionTree tree;
    buildPartition(tree);
    const BinarySpacePartitionTreeSource source(tree);
    const BinaryTreeLayout layout(source);

    EXPECT_EQ(layout.getNumberOfBoxes(), 5);
    EXPECT_EQ(layout.getElement(3), 0);
    EXPECT_EQ(layout.getElement(4), 0);
    EXPECT_EQ(layout.getBoxOfLeaf(0), 3);
}

TEST(BinaryTreeSourceTest, given_aBranch_when_laidOut_then_itsTopIsTheRoot)
{
    BinarySpacePartitionTree tree;
    buildPartition(tree);
    const BinarySpacePartitionTreeSource source(tree, BinarySpacePartitionElement::ofNode(1));
    const BinaryTreeLayout layout(source);

    EXPECT_EQ(layout.getNumberOfBoxes(), 3);
    EXPECT_EQ(layout.getElement(0), 1);
    EXPECT_EQ(layout.getBoxOfNode(0), BinaryTreeLayout::NO_BOX);
}

TEST(BinaryTreeSourceTest, given_aPartitionOfOneLeaf_when_laidOut_then_itIsOneBox)
{
    BinarySpacePartitionTree tree;
    tree.addLeaf(unitBox());
    tree.finish();
    const BinarySpacePartitionTreeSource source(tree);
    const BinaryTreeLayout layout(source);

    EXPECT_EQ(layout.getNumberOfBoxes(), 1);
    EXPECT_TRUE(layout.isLeaf(0));
}

TEST(BinaryTreeSourceTest, given_aDamagedTree_when_laidOut_then_whatDoesNotExistIsLeftOut)
{
    const DamagedTreeSource source;
    const BinaryTreeLayout layout(source);

    EXPECT_EQ(layout.getNumberOfBoxes(), 2);
    EXPECT_EQ(layout.getChildBox(1, 0), BinaryTreeLayout::NO_BOX);
    EXPECT_EQ(layout.getChildBox(1, 1), BinaryTreeLayout::NO_BOX);
}

VITRAL_TEST_MAIN()
