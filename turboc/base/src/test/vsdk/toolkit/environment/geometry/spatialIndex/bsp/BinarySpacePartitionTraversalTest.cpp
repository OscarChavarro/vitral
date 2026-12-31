#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/util/ArrayList.h"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafSet.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.h"

/*
The walks that the programs do over a partition: the cell of a leaf, the order
from the eye, the leaves of a box and the copy of the tables. They use the
public interface alone, over a tree of random planes. All the numbers are small
integers: each test is exact, and many points are on a plane.
*/

enum {
    LEVELS = 7,
    NODE_COUNT = (1 << LEVELS) - 1,
    LEAF_COUNT = 1 << LEVELS
};

static double integer(Random &random, int limit) { return random.nextInt(2*limit + 1) - limit; }

static Vector3Dd latticePoint(Random &random) {
    const double x = integer(random, 8);
    const double y = integer(random, 8);
    const double z = integer(random, 8);
    return Vector3Dd(x, y, z);
}

static BinarySpacePartitionElement childOf(int nodeIndex, int side) {
    const int child = 2*nodeIndex + 1 + side;
    if ( child < NODE_COUNT ) {
        return BinarySpacePartitionElement::ofNode(child);
    }
    return BinarySpacePartitionElement::ofLeaf(child - NODE_COUNT);
}

/* All the branches have `LEVELS` nodes: the children of the node i are 2i + 1 and 2i + 2 */
static void buildRandomTree(BinarySpacePartitionTree &tree, Random &random) {
    const AxisAlignedBoundingBox bounds(Vector3Dd(-8, -8, -8), Vector3Dd(8, 8, 8));
    int i;
    for ( i = 0; i < NODE_COUNT; i++ ) {
        Vector3Dd normal(0, 0, 0);
        while ( normal.equals(Vector3Dd(0, 0, 0)) ) {
            const double x = integer(random, 2);
            const double y = integer(random, 2);
            const double z = integer(random, 2);
            normal = Vector3Dd(x, y, z);
        }
        const Vector3Dd point = latticePoint(random);
        tree.addPlane(InfinitePlane(normal.x(), normal.y(), normal.z(), -normal.dotProduct(point)));
        tree.addNode(i, childOf(i, 0), childOf(i, 1), bounds);
    }
    for ( i = 0; i < LEAF_COUNT; i++ ) {
        tree.addLeaf(bounds);
    }
    tree.finish();
}

/* If a point is on the side of the leaf of all the planes of its branch */
static BOOLEAN isInCell(const BinarySpacePartitionTree &tree, int leaf, const Vector3Dd &point) {
    BinarySpacePartitionElement child = BinarySpacePartitionElement::ofLeaf(leaf);
    for ( BinarySpacePartitionElement node = tree.getParent(child); !node.isNone(); node = tree.getParent(node) ) {
        const BOOLEAN leafIsInFront = tree.getChild(node, 0).equals(child);
        if ( (tree.getPlaneOf(node).pointDistance(point) > 0) != leafIsInFront ) {
            return FALSE;
        }
        child = node;
    }
    return TRUE;
}

TEST(BinarySpacePartitionTraversalTest, given_randomPoints_when_theCellsAreMadeFromTheirBranches_then_eachPointIsInOne) {
    // 1. Arrange
    Random random(11);
    BinarySpacePartitionTree tree;
    buildRandomTree(tree, random);
    long pointsOnAPlane = 0;

    for ( int i = 0; i < 2000; i++ ) {
        const Vector3Dd point = latticePoint(random);

        // 2. Action
        const int leaf = tree.findLeaf(point);

        // 3. Assert
        int j;
        for ( j = 0; j < LEAF_COUNT; j++ ) {
            ASSERT_EQ(j == leaf, isInCell(tree, j, point));
        }
        for ( j = 0; j < NODE_COUNT; j++ ) {
            pointsOnAPlane += tree.getPlane(j).pointDistance(point) == 0;
        }
    }
    EXPECT_GT(pointsOnAPlane, 1000);
}

static void visitFromFrontToBack(const BinarySpacePartitionTree &tree, const BinarySpacePartitionElement &element,
    const Vector3Dd &eye, ArrayList<int> &order) {
    if ( element.isLeaf() ) {
        order.add(element.getIndex());
        return;
    }
    const int side = tree.getPlaneOf(element).pointDistance(eye) > 0 ? 0 : 1;
    visitFromFrontToBack(tree, tree.getChild(element, side), eye, order);
    visitFromFrontToBack(tree, tree.getChild(element, 1 - side), eye, order);
}

TEST(BinarySpacePartitionTraversalTest, given_anEye_when_theSideOfTheEyeGoesFirst_then_aRayMeetsTheLeavesInThatOrder) {
    Random random(12);
    BinarySpacePartitionTree tree;
    buildRandomTree(tree, random);
    for ( int i = 0; i < 50; i++ ) {
        // 1. Arrange
        const Vector3Dd eye = latticePoint(random);

        // 2. Action
        ArrayList<int> order;
        visitFromFrontToBack(tree, tree.getRoot(), eye, order);

        // 3. Assert
        ASSERT_EQ(LEAF_COUNT, (int)order.size());
        int places[LEAF_COUNT];
        int j;
        for ( j = 0; j < LEAF_COUNT; j++ ) {
            places[j] = -1;
        }
        for ( j = 0; j < LEAF_COUNT; j++ ) {
            ASSERT_EQ(-1, places[order.get(j)]);
            places[order.get(j)] = j;
        }
        ASSERT_EQ(0, places[tree.findLeaf(eye)]);
        for ( j = 0; j < 20; j++ ) {
            const Vector3Dd step = latticePoint(random);
            int last = 0;
            for ( int k = 0; k <= 64; k++ ) {  // Sixty-fourths are exact
                const int place = places[tree.findLeaf(eye.add(step.multiply(k/64.0)))];
                ASSERT_LE(last, place);
                last = place;
            }
        }
    }
}

static void addLeavesOfBox(const BinarySpacePartitionTree &tree, const BinarySpacePartitionElement &element,
    const AxisAlignedBoundingBox &box, BinarySpacePartitionLeafSet &leaves) {
    if ( element.isLeaf() ) {
        leaves.add(element.getIndex());
        return;
    }
    const int sides = tree.getSidesOfBox(element, box);
    if ( sides & BinarySpacePartitionTree::FRONT ) {
        addLeavesOfBox(tree, tree.getChild(element, 0), box, leaves);
    }
    if ( sides & BinarySpacePartitionTree::BACK ) {
        addLeavesOfBox(tree, tree.getChild(element, 1), box, leaves);
    }
}

TEST(BinarySpacePartitionTraversalTest, given_randomBoxes_when_theirLeavesAreCollected_then_theyHaveTheInsideOfTheBox) {
    Random random(13);
    BinarySpacePartitionTree tree;
    buildRandomTree(tree, random);
    long discarded = 0;
    for ( int i = 0; i < 300; i++ ) {
        // 1. Arrange
        const Vector3Dd minimum = latticePoint(random);
        const double sizeX = 1 + random.nextInt(4);
        const double sizeY = 1 + random.nextInt(4);
        const double sizeZ = 1 + random.nextInt(4);
        const Vector3Dd size(sizeX, sizeY, sizeZ);

        // 2. Action
        BinarySpacePartitionLeafSet leaves(tree.getLeafCount());
        addLeavesOfBox(tree, tree.getRoot(), AxisAlignedBoundingBox(minimum, minimum.add(size)), leaves);

        // 3. Assert: the points inside. One on a face can belong to a leaf that the box only touches
        int j;
        for ( j = 0; j < 50; j++ ) {
            const double x = sizeX*(1 + random.nextInt(63))/64;
            const double y = sizeY*(1 + random.nextInt(63))/64;
            const double z = sizeZ*(1 + random.nextInt(63))/64;
            const Vector3Dd inside = minimum.add(Vector3Dd(x, y, z));
            ASSERT_TRUE(leaves.contains(tree.findLeaf(inside)));
        }
        for ( j = 0; j < LEAF_COUNT; j++ ) {
            discarded += !leaves.contains(j);
        }
    }
    EXPECT_GT(discarded, 300L*LEAF_COUNT/2);
}

TEST(BinarySpacePartitionTraversalTest, given_theTablesOfATree_when_anotherOneIsMadeFromThem_then_itIsTheSame) {
    // 1. Arrange
    Random random(14);
    BinarySpacePartitionTree tree;
    buildRandomTree(tree, random);

    // 2. Action
    BinarySpacePartitionTree copy;
    int i;
    for ( i = 0; i < tree.getPlaneCount(); i++ ) {
        copy.addPlane(tree.getPlane(i));
    }
    for ( i = 0; i < tree.getNodeCount(); i++ ) {
        const BinarySpacePartitionElement node = BinarySpacePartitionElement::ofNode(i);
        copy.addNode(tree.getPlaneIndexOf(node), tree.getChild(node, 0), tree.getChild(node, 1), tree.getBounds(node));
    }
    for ( i = 0; i < tree.getLeafCount(); i++ ) {
        copy.addLeaf(tree.getBounds(BinarySpacePartitionElement::ofLeaf(i)));
    }
    copy.finish();

    // 3. Assert
    for ( i = 0; i < 2000; i++ ) {
        const Vector3Dd point = latticePoint(random);
        ASSERT_EQ(tree.findLeaf(point), copy.findLeaf(point));
    }
}

VITRAL_TEST_MAIN()
