#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.h"

// C++ port note: the messages streamed into the failed expectations of the
// cpp port (<< i) are not printed.

static AxisAlignedBoundingBox box(double x0, double y0, double x1, double y1) {
    return AxisAlignedBoundingBox(Vector3Dd(x0, y0, 0), Vector3Dd(x1, y1, 1));
}

static BinarySpacePartitionElement node(int index) { return BinarySpacePartitionElement::ofNode(index); }
static BinarySpacePartitionElement leaf(int index) { return BinarySpacePartitionElement::ofLeaf(index); }

static double coordinate(Random &random) { return 4*random.nextDouble() - 2; }

/*
The square [-1, 1] x [-1, 1]: x = 0 splits it, y = 0 splits the front, and the
diagonal x + y = -0.5 the back. The leaf 0 is shared by both branches. The
node 3 is the root of a second tree, over the same planes.
*/
static void buildTree(BinarySpacePartitionTree &tree) {
    tree.addPlane(InfinitePlane(1, 0, 0, 0));
    tree.addPlane(InfinitePlane(0, 1, 0, 0));
    tree.addPlane(InfinitePlane(1, 1, 0, 0.5));
    tree.addNode(0, node(1), node(2), box(-1, -1, 1, 1));
    tree.addNode(1, leaf(1), leaf(0), box(0, -1, 1, 1));
    tree.addNode(2, leaf(2), leaf(0), box(-1, -1, 0, 1));
    tree.addNode(1, leaf(3), leaf(4), box(-1, -1, 1, 1));
    for ( int i = 0; i < 5; i++ ) {
        tree.addLeaf(box(-i, -1, i, 1));
    }
    tree.finish();
}

TEST(BinarySpacePartitionTreeTest, given_randomPoints_when_theirLeafIsSearched_then_itIsTheOneThatHasThem) {
    BinarySpacePartitionTree tree;
    buildTree(tree);
    Random random(1);
    for ( int i = 0; i < 2000; i++ ) {
        // 1. Arrange
        const double x = 2*random.nextDouble() - 1;
        const double y = 2*random.nextDouble() - 1;
        const int expected = x > 0 ? (y > 0 ? 1 : 0) : (x + y > -0.5 ? 2 : 0);

        // 2. Action and assert
        ASSERT_EQ(expected, tree.findLeaf(Vector3Dd(x, y, 0.5)));
        ASSERT_EQ(y > 0 ? 3 : 4, tree.findLeaf(Vector3Dd(x, y, 0.5), node(3)));
    }
}

TEST(BinarySpacePartitionTreeTest, given_aPointOnAPlane_when_itsLeafIsSearched_then_itIsBehindThePlane) {
    BinarySpacePartitionTree tree;
    buildTree(tree);
    EXPECT_EQ(2, tree.findLeaf(Vector3Dd(0, 0.5, 0)));
    EXPECT_EQ(0, tree.findLeaf(Vector3Dd(0.5, 0, 0)));
    EXPECT_EQ(0, tree.findLeaf(Vector3Dd(-0.25, -0.25, 0)));
}

TEST(BinarySpacePartitionTreeTest, given_randomBoxes_when_theirSidesAreAsked_then_theyAreThoseOfTheirCorners) {
    Random random(3);
    for ( int i = 0; i < 5000; i++ ) {
        // 1. Arrange
        const int axis = i % 4;  // The last one is an oblique plane
        double coefficients[4];
        int c;
        for ( c = 0; c < 3; c++ ) {
            coefficients[c] = axis == 3 ? coordinate(random) : (axis == c ? 1.0 : 0.0);
        }
        coefficients[3] = coordinate(random);
        const InfinitePlane plane(coefficients[0], coefficients[1], coefficients[2], coefficients[3]);
        BinarySpacePartitionTree tree;
        tree.addPlane(plane);
        tree.addNode(0, leaf(0), leaf(0), box(0, 0, 1, 1));
        tree.addLeaf(box(0, 0, 1, 1));
        tree.finish();
        double lowest[3];
        for ( c = 0; c < 3; c++ ) {
            lowest[c] = coordinate(random);
        }
        double size[3];
        for ( c = 0; c < 3; c++ ) {
            size[c] = random.nextDouble();
        }
        const Vector3Dd minimum(lowest[0], lowest[1], lowest[2]);
        const AxisAlignedBoundingBox given(minimum, minimum.add(Vector3Dd(size[0], size[1], size[2])));

        // 2. Action
        const int sides = tree.getSidesOfBox(tree.getRoot(), given);

        // 3. Assert
        Vector3Dd corners[8];
        given.corners(corners);
        int expected = 0;
        for ( int corner = 0; corner < 8; corner++ ) {
            expected |= plane.pointDistance(corners[corner]) > 0 ?
                BinarySpacePartitionTree::FRONT : BinarySpacePartitionTree::BACK;
        }
        ASSERT_EQ(expected, sides);
    }
}

TEST(BinarySpacePartitionTreeTest, given_boxesThatTouchAPlane_when_theirSidesAreAsked_then_theyAreWhereTheBoxIs) {
    BinarySpacePartitionTree tree;
    buildTree(tree);
    EXPECT_EQ(BinarySpacePartitionTree::FRONT, tree.getSidesOfBox(node(0), box(0, 0, 1, 1)));
    EXPECT_EQ(BinarySpacePartitionTree::BACK, tree.getSidesOfBox(node(0), box(-1, 0, 0, 1)));
    EXPECT_EQ(BinarySpacePartitionTree::FRONT, tree.getSidesOfBox(node(2), box(-0.25, -0.25, 1, 1)));
    EXPECT_EQ(BinarySpacePartitionTree::BACK, tree.getSidesOfBox(node(2), box(-1, -1, -0.25, -0.25)));
}

TEST(BinarySpacePartitionTreeTest, given_aTree_when_itsElementsAreAsked_then_theirPartsAreKnown) {
    BinarySpacePartitionTree tree;
    buildTree(tree);
    EXPECT_TRUE(tree.getRoot().equals(node(0)));
    EXPECT_TRUE(tree.getChild(node(0), 1).equals(node(2)));
    EXPECT_TRUE(tree.getParent(node(0)).isNone());
    EXPECT_TRUE(tree.getParent(node(3)).isNone());
    EXPECT_TRUE(tree.getParent(node(2)).equals(node(0)));
    EXPECT_TRUE(tree.getParent(leaf(1)).equals(node(1)));
    EXPECT_TRUE(tree.getParent(leaf(0)).equals(node(2)));  // shared: the last one
    EXPECT_EQ(&tree.getPlane(1), &tree.getPlaneOf(node(3)));
    EXPECT_EQ(1, tree.getPlaneIndexOf(node(3)));
    EXPECT_EQ(3.0, tree.getBounds(leaf(3)).getMax().x());
    EXPECT_EQ(0.0, tree.getBounds(node(1)).getMin().x());
}

TEST(BinarySpacePartitionTreeTest, given_noNodes_when_aLeafIsSearched_then_itIsTheOnlyOne) {
    BinarySpacePartitionTree tree;
    tree.addLeaf(box(0, 0, 1, 1));
    tree.finish();
    EXPECT_EQ(0, tree.findLeaf(Vector3Dd(5, 5, 5)));
}

TEST(BinarySpacePartitionTreeTest, given_wrongIndices_when_aTreeIsFinished_then_itIsRejected) {
    const int planeIndices[6] = {1, -1, 0, 0, 0, 0};
    BinarySpacePartitionElement children[6][2];
    int i;
    for ( i = 0; i < 6; i++ ) {
        children[i][0] = leaf(0);
        children[i][1] = leaf(0);
    }
    children[2][0] = leaf(1);
    children[3][1] = node(2);
    children[4][1] = BinarySpacePartitionElement();
    children[5][0] = node(1);
    children[5][1] = node(1);
    for ( i = 0; i < 6; i++ ) {
        BinarySpacePartitionTree tree;
        tree.addPlane(InfinitePlane(1, 0, 0, 0));
        tree.addNode(planeIndices[i], children[i][0], children[i][1], box(0, 0, 1, 1));
        tree.addNode(0, leaf(0), leaf(0), box(0, 0, 1, 1));
        tree.addLeaf(box(0, 0, 1, 1));
        EXPECT_THROW(tree.finish(), IllegalArgumentException);
    }
    EXPECT_THROW(BinarySpacePartitionTree().finish(), IllegalArgumentException);
}

TEST(BinarySpacePartitionTreeTest, given_nodesInACycle_when_aTreeIsFinished_then_itIsRejected) {
    // The children in front of the nodes 0, 1 and 2; behind them there is a leaf
    BinarySpacePartitionElement fronts[3][3];
    int i;
    int j;
    for ( i = 0; i < 3; i++ ) {
        for ( j = 0; j < 3; j++ ) {
            fronts[i][j] = leaf(0);
        }
    }
    fronts[0][0] = node(0);  // The node 0 is below itself
    fronts[1][1] = node(0);  // The node 0 is not a root
    fronts[2][1] = node(2);  // A cycle out of the first tree
    fronts[2][2] = node(1);
    for ( i = 0; i < 3; i++ ) {
        BinarySpacePartitionTree tree;
        tree.addPlane(InfinitePlane(1, 0, 0, 0));
        tree.addLeaf(box(0, 0, 1, 1));
        for ( j = 0; j < 3; j++ ) {
            tree.addNode(0, fronts[i][j], leaf(0), box(0, 0, 1, 1));
        }
        EXPECT_THROW(tree.finish(), IllegalArgumentException);
    }
}

TEST(BinarySpacePartitionTreeTest, given_planesThatAreNotNormalized_when_theyAreAsked_then_theyAreAsTheyWereGiven) {
    BinarySpacePartitionTree tree;
    EXPECT_EQ(0, tree.addPlane(InfinitePlane(0, 3, 4, -10)));
    EXPECT_EQ(1, tree.addPlane(InfinitePlane(0, 0, -2, 1)));
    EXPECT_EQ(2, tree.getPlaneCount());
    EXPECT_TRUE(tree.getPlane(0).getCoefficients().equals(Vector3Dd(0, 3, 4)));
    EXPECT_EQ(-10.0, tree.getPlane(0).getConstantCoefficient());
    EXPECT_EQ(15.0, tree.getPlane(0).pointDistance(Vector3Dd(7, 3, 4)));
    EXPECT_EQ(3.0, tree.getPlane(0).signedDistance(Vector3Dd(7, 3, 4)));
}

TEST(BinarySpacePartitionTreeTest, given_aFinishedTree_when_somethingIsAdded_then_itIsRejected) {
    BinarySpacePartitionTree tree;
    buildTree(tree);
    EXPECT_THROW(tree.addPlane(InfinitePlane(1, 0, 0, 0)), IllegalStateException);
    EXPECT_THROW(tree.addNode(0, leaf(0), leaf(0), box(0, 0, 1, 1)), IllegalStateException);
    EXPECT_THROW(tree.addLeaf(box(0, 0, 1, 1)), IllegalStateException);
    EXPECT_THROW(tree.finish(), IllegalStateException);
}

VITRAL_TEST_MAIN()
