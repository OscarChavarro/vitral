#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"
#include "vsdk/toolkit/render/BinaryTreeLayout.h"
#include "vsdk/toolkit/render/doom/DoomBspTreeSource.h"

/*
C++ counterpart of Java's `BinaryTreeLayoutTest`: trees written as the node
builders do, the root last.
*/
namespace {

const double EPS = 1.0e-9;

DoomBspNode node(int rightChild, int leftChild)
{
    return DoomBspNode(Vector2Di(0, 0), Vector2Di(0, 64), Bounds2Di(), Bounds2Di(), rightChild, leftChild);
}

int leaf(int index)
{
    return index | DoomBspNode::LEAF_FLAG;
}

/// Node 2 has node 0 at its right and node 1 at its left; nodes 0 and 1 have the leaves 0 to 3
DoomBspTree balanced()
{
    java::ArrayList<DoomBspNode> nodes;
    nodes.add(node(leaf(0), leaf(1)));
    nodes.add(node(leaf(2), leaf(3)));
    nodes.add(node(0, 1));
    return DoomBspTree(nodes);
}

/// A chain to the left: node 2 has the leaf 0 at its right and node 1 at its left, and so on
DoomBspTree chain()
{
    java::ArrayList<DoomBspNode> nodes;
    nodes.add(node(leaf(2), leaf(3)));
    nodes.add(node(leaf(1), 0));
    nodes.add(node(leaf(0), 1));
    return DoomBspTree(nodes);
}

}

TEST(BinaryTreeLayoutTest, BoxesGoInTheOrderOfTheLevelsFromTheRoot)
{
    // Action
    const BinaryTreeLayout layout{DoomBspTreeSource(balanced())};

    // Assert: the root, its left and its right child, then the four leaves
    EXPECT_EQ(layout.getNumberOfBoxes(), 7);
    EXPECT_EQ(layout.getElement(0), 2);
    EXPECT_EQ(layout.getElement(1), 1);
    EXPECT_EQ(layout.getElement(2), 0);
    EXPECT_TRUE(layout.isLeaf(3));
    EXPECT_EQ(layout.getBoxOfNode(2), 0);
    EXPECT_EQ(layout.getChildBox(0, 0), 2);
    EXPECT_EQ(layout.getChildBox(0, 1), 1);
    EXPECT_EQ(layout.getParent(5), 2);
    EXPECT_EQ(layout.getDepth(6), 2);
    EXPECT_NEAR(layout.getY(6), 2 * BinaryTreeLayout::LEVEL_HEIGHT, EPS);
}

TEST(BinaryTreeLayoutTest, TheLeavesArePackedWithTheGap)
{
    // Action
    const BinaryTreeLayout layout{DoomBspTreeSource(balanced())};

    // Assert: the root at the origin, symmetric, and the four leaves side by side with GAP between them
    const double leafStep = BinaryTreeLayout::LEAF_WIDTH + BinaryTreeLayout::GAP;
    EXPECT_NEAR(layout.getX(0), 0.0, EPS);
    EXPECT_NEAR(layout.getX(1), -leafStep, EPS);
    EXPECT_NEAR(layout.getX(2), leafStep, EPS);
    for ( int box = 3; box < 6; box++ ) {
        EXPECT_NEAR(layout.getX(box + 1) - layout.getX(box), leafStep, EPS);
    }
    double bounds[4];
    layout.calculateBounds(bounds);
    EXPECT_NEAR(bounds[0], -1.5 * leafStep - BinaryTreeLayout::LEAF_WIDTH / 2.0, EPS);
    EXPECT_NEAR(bounds[2], -bounds[0], EPS);
}

TEST(BinaryTreeLayoutTest, ALeafNearTheRootDoesNotWidenTheLevelsBelowIt)
{
    // Action
    const BinaryTreeLayout layout{DoomBspTreeSource(chain())};

    // Assert: the leaf 0 at the right of the root is nearer to the subtree of the left than a whole column away
    const int leafOfTheRoot = layout.getChildBox(0, 0);
    const int nodeOfTheLeft = layout.getChildBox(0, 1);
    EXPECT_TRUE(layout.isLeaf(leafOfTheRoot));
    EXPECT_NEAR(layout.getX(leafOfTheRoot) - layout.getX(nodeOfTheLeft),
                (BinaryTreeLayout::NODE_WIDTH + BinaryTreeLayout::LEAF_WIDTH) / 2.0 + BinaryTreeLayout::GAP,
                EPS);
}

TEST(BinaryTreeLayoutTest, ChildrenHaveColorsOfTheirOwn)
{
    // Action
    const BinaryTreeLayout layout{DoomBspTreeSource(balanced())};

    // Assert
    const ColorRgb* right = layout.getChildColor(2, 0);
    const ColorRgb* left = layout.getChildColor(2, 1);
    ASSERT_NE(right, nullptr);
    ASSERT_NE(left, nullptr);
    EXPECT_NEAR(right->getR(), layout.getColor(2).getR(), EPS);
    EXPECT_GT(right->distance(*left), 0.1);
    EXPECT_EQ(layout.getChildColor(7, 0), nullptr);
    // The first color is a pastel red
    EXPECT_GT(BinaryTreeLayout::colorOf(0).getR(), BinaryTreeLayout::colorOf(0).getG());
}

TEST(BinaryTreeLayoutTest, PicksTheNodeUnderAPoint)
{
    // Arrange
    const BinaryTreeLayout layout{DoomBspTreeSource(balanced())};

    // Assert
    EXPECT_EQ(layout.pickNode(0.0, 0.0), 2);
    EXPECT_EQ(layout.pickNode(layout.getX(2) + 5.0, layout.getY(2) - 5.0), 0);
    EXPECT_EQ(layout.pickNode(layout.getX(3), layout.getY(3)), -1);
    EXPECT_EQ(layout.pickNode(1000.0, 0.0), -1);
}

TEST(BinaryTreeLayoutTest, BoxesOfNodesAndOfLeavesArePicked)
{
    // Action
    const BinaryTreeLayout layout{DoomBspTreeSource(balanced())};
    const int leaf = layout.getElement(3);

    // Assert
    EXPECT_TRUE(layout.isLeaf(3));
    EXPECT_EQ(layout.pickBox(0.0, 0.0), 0);
    EXPECT_EQ(layout.pickBox(layout.getX(3), layout.getY(3)), 3);
    EXPECT_EQ(layout.pickBox(1000.0, 0.0), BinaryTreeLayout::NO_BOX);
    EXPECT_EQ(layout.getBoxOfLeaf(leaf), 3);
    EXPECT_EQ(layout.getBoxOfLeaf(99), BinaryTreeLayout::NO_BOX);
}

TEST(BinaryTreeLayoutTest, ATreeWithoutRootHasNoBoxes)
{
    // Action
    const java::ArrayList<DoomBspNode> noNodes;
    const BinaryTreeLayout layout{DoomBspTreeSource(DoomBspTree(noNodes))};

    // Assert
    EXPECT_EQ(layout.getNumberOfBoxes(), 0);
    EXPECT_EQ(layout.getBoxOfNode(0), BinaryTreeLayout::NO_BOX);
}
