#include <gtest/gtest.h>
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafObjects.h"

static const AxisAlignedBoundingBox BOX(Vector3Dd(-8, -8, -8), Vector3Dd(8, 8, 8));

static BinarySpacePartitionElement node(int index) { return BinarySpacePartitionElement::ofNode(index); }
static BinarySpacePartitionElement leaf(int index) { return BinarySpacePartitionElement::ofLeaf(index); }

static void addBox(java::ArrayList<double> &boxes, const Vector3Dd &low, const Vector3Dd &high) {
    for ( int k = 0; k < 6; k++ ) {
        boxes.add(k < 3 ? low.component(k) : high.component(k - 3));
    }
}

static bool contains(const BinarySpacePartitionLeafObjects &objects, int leafIndex, int object) {
    for ( int i = 0; i < objects.getCount(leafIndex); i++ ) {
        if ( objects.getObject(leafIndex, i) == object ) {
            return true;
        }
    }
    return false;
}

/* In front of x = 0 the leaf 0; behind it, in front of y = 0 the leaf 1, and behind both, the leaf 0 again */
static void buildTreeWithASharedLeaf(BinarySpacePartitionTree &tree) {
    tree.addPlane(InfinitePlane(1, 0, 0, 0));
    tree.addPlane(InfinitePlane(0, 1, 0, 0));
    tree.addNode(0, leaf(0), node(1), BOX);
    tree.addNode(1, leaf(1), leaf(0), BOX);
    tree.addLeaf(BOX);
    tree.addLeaf(BOX);
    tree.finish();
}

TEST(BinarySpacePartitionLeafObjectsTest, given_boxesInATree_when_theirLeavesAreFound_then_eachLeafHasTheOnesThatTouchIt) {
    // 1. Arrange
    BinarySpacePartitionTree tree;
    buildTreeWithASharedLeaf(tree);
    java::ArrayList<double> boxes;
    addBox(boxes, Vector3Dd(1, 1, 1), Vector3Dd(2, 2, 2));
    addBox(boxes, Vector3Dd(-2, 1, 1), Vector3Dd(-1, 2, 2));
    addBox(boxes, Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1));

    // 2. Action
    const BinarySpacePartitionLeafObjects objects(tree, boxes);

    // 3. Assert: the last one is at the three sides. The leaf 0 has the list of its parent, the node 1
    EXPECT_EQ(3, objects.getObjectCount());
    EXPECT_EQ(BinarySpacePartitionLeafObjects::NO_LIST, objects.getList(0, 1));
    EXPECT_EQ(1, objects.getList(1, 0));
    EXPECT_EQ(0, objects.getList(1, 1));
    ASSERT_EQ(1, objects.getCount(0));
    EXPECT_EQ(2, objects.getObject(0, 0));
    const int front = objects.getList(0, 0);
    EXPECT_EQ(2, front);
    ASSERT_EQ(2, objects.getCount(front));
    EXPECT_EQ(0, objects.getObject(front, 0));
    EXPECT_EQ(2, objects.getObject(front, 1));
    ASSERT_EQ(2, objects.getCount(1));
    EXPECT_EQ(1, objects.getObject(1, 0));
    EXPECT_EQ(2, objects.getObject(1, 1));
}

TEST(BinarySpacePartitionLeafObjectsTest, given_aBoxThatEndsOnAPlane_when_itsLeavesAreFound_then_itIsAtBothSides) {
    BinarySpacePartitionTree tree;
    buildTreeWithASharedLeaf(tree);
    java::ArrayList<double> boxes;
    addBox(boxes, Vector3Dd(0, 1, 1), Vector3Dd(2, 2, 2));
    addBox(boxes, Vector3Dd(-2, 1, 1), Vector3Dd(0, 2, 2));

    const BinarySpacePartitionLeafObjects objects(tree, boxes);

    EXPECT_EQ(2, objects.getCount(objects.getList(0, 0)));
    EXPECT_EQ(2, objects.getCount(1));
    EXPECT_EQ(0, objects.getCount(0));
}

TEST(BinarySpacePartitionLeafObjectsTest, given_aNodeWithTheSameLeafAtBothSides_when_itsListsAreAsked_then_theyAreTwo) {
    BinarySpacePartitionTree tree;
    tree.addPlane(InfinitePlane(1, 0, 0, 0));
    tree.addNode(0, leaf(0), leaf(0), BOX);
    tree.addLeaf(BOX);
    tree.finish();
    java::ArrayList<double> boxes;
    addBox(boxes, Vector3Dd(-2, 1, 1), Vector3Dd(-1, 2, 2));

    const BinarySpacePartitionLeafObjects objects(tree, boxes);

    EXPECT_EQ(0, objects.getList(0, 0));
    EXPECT_EQ(1, objects.getList(0, 1));
    EXPECT_EQ(0, objects.getCount(0));
    EXPECT_EQ(1, objects.getCount(1));
}

TEST(BinarySpacePartitionLeafObjectsTest, given_anEmptyBox_when_theLeavesAreFound_then_itIsInNone) {
    BinarySpacePartitionTree tree;
    buildTreeWithASharedLeaf(tree);
    java::ArrayList<double> boxes;
    const AxisAlignedBoundingBox none = AxisAlignedBoundingBox::empty();
    addBox(boxes, none.getMin(), none.getMax());

    const BinarySpacePartitionLeafObjects objects(tree, boxes);

    EXPECT_EQ(1, objects.getObjectCount());
    EXPECT_EQ(0, objects.getCount(0));
    EXPECT_EQ(0, objects.getCount(1));
}

TEST(BinarySpacePartitionLeafObjectsTest, given_aTreeWithoutNodes_when_theLeavesAreFound_then_itsLeafHasAll) {
    BinarySpacePartitionTree tree;
    tree.addLeaf(BOX);
    tree.finish();
    java::ArrayList<double> boxes;
    addBox(boxes, Vector3Dd(1, 1, 1), Vector3Dd(2, 2, 2));
    addBox(boxes, Vector3Dd(20, 1, 1), Vector3Dd(22, 2, 2));

    const BinarySpacePartitionLeafObjects objects(tree, boxes);

    EXPECT_EQ(2, objects.getCount(0));
}

TEST(BinarySpacePartitionLeafObjectsTest, given_randomPointsOfBoxes_when_theirLeavesAreFound_then_theyHaveTheBox) {
    // 1. Arrange
    java::Random random(3);
    const auto place = [&random]() { return 16*random.nextDouble() - 8; };
    constexpr int NODES = 31;
    BinarySpacePartitionTree tree;
    for ( int i = 0; i < NODES; i++ ) {
        tree.addPlane(InfinitePlane(Vector3Dd(place(), place(), place()), Vector3Dd(place(), place(), place())));
        const int child = 2*i + 1;
        tree.addNode(i, child < NODES ? node(child) : leaf(child - NODES),
            child < NODES ? node(child + 1) : leaf(child + 1 - NODES), BOX);
    }
    for ( int i = 0; i <= NODES; i++ ) {
        tree.addLeaf(BOX);
    }
    tree.finish();
    java::ArrayList<double> boxes;
    constexpr int COUNT = 100;
    for ( int i = 0; i < COUNT; i++ ) {
        const Vector3Dd low(place(), place(), place());
        addBox(boxes, low, low.add(Vector3Dd(random.nextDouble(), random.nextDouble(), random.nextDouble())));
    }

    // 2. Action
    const BinarySpacePartitionLeafObjects objects(tree, boxes);

    // 3. Assert
    for ( int i = 0; i < COUNT; i++ ) {
        for ( int k = 0; k < 50; k++ ) {
            Vector3Dd point;
            for ( int axis = 0; axis < 3; axis++ ) {
                const double low = boxes.get(6*i + axis);
                point = point.withComponent(axis, low + (boxes.get(6*i + 3 + axis) - low)*random.nextDouble());
            }
            ASSERT_TRUE(contains(objects, tree.findLeaf(point), i));
        }
    }
}
