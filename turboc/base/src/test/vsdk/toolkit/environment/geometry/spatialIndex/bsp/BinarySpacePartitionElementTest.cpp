#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.h"

TEST(BinarySpacePartitionElementTest, given_indices_when_elementsAreMade_then_theirKindAndIndexAreKept) {
    for ( int i = 0; i < 3; i++ ) {
        const BinarySpacePartitionElement node = BinarySpacePartitionElement::ofNode(i);
        EXPECT_TRUE(node.isNode());
        EXPECT_FALSE(node.isLeaf());
        EXPECT_FALSE(node.isNone());
        EXPECT_EQ(i, node.getIndex());

        const BinarySpacePartitionElement leaf = BinarySpacePartitionElement::ofLeaf(i);
        EXPECT_TRUE(leaf.isLeaf());
        EXPECT_FALSE(leaf.isNode());
        EXPECT_FALSE(leaf.isNone());
        EXPECT_EQ(i, leaf.getIndex());
    }
}

TEST(BinarySpacePartitionElementTest, given_noElement_when_itsKindIsAsked_then_itHasNone) {
    const BinarySpacePartitionElement none;
    EXPECT_TRUE(none.isNone());
    EXPECT_FALSE(none.isNode());
    EXPECT_FALSE(none.isLeaf());
}

TEST(BinarySpacePartitionElementTest, given_theSameIndex_when_aNodeAndALeafAreCompared_then_theyAreDifferent) {
    const BinarySpacePartitionElement node = BinarySpacePartitionElement::ofNode(4);
    EXPECT_TRUE(node.equals(BinarySpacePartitionElement::ofNode(4)));
    EXPECT_FALSE(node.equals(BinarySpacePartitionElement::ofNode(5)));
    EXPECT_FALSE(node.equals(BinarySpacePartitionElement::ofLeaf(4)));
    EXPECT_FALSE(node.equals(BinarySpacePartitionElement()));
    EXPECT_TRUE(BinarySpacePartitionElement().equals(BinarySpacePartitionElement()));

    // C++ port note: the lists of this port compare their elements with `equals`
    ArrayList<BinarySpacePartitionElement> elements;
    elements.add(BinarySpacePartitionElement::ofLeaf(4));
    elements.add(node);
    EXPECT_EQ(1, elements.indexOf(node));
}

VITRAL_TEST_MAIN()
