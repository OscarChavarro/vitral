package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.HashMap;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElementTest.cpp`;
each test method has the name of its cpp test.
The last test is of the `Object` methods, which cpp does not have.
*/
class BinarySpacePartitionElementTest
{
    @Test
    void given_indices_when_elementsAreMade_then_theirKindAndIndexAreKept()
    {
        for ( int i = 0; i < 3; i++ ) {
            final BinarySpacePartitionElement node = BinarySpacePartitionElement.ofNode(i);
            expectTrue(node.isNode());
            expectFalse(node.isLeaf());
            expectFalse(node.isNone());
            expectEq(i, node.getIndex());

            final BinarySpacePartitionElement leaf = BinarySpacePartitionElement.ofLeaf(i);
            expectTrue(leaf.isLeaf());
            expectFalse(leaf.isNode());
            expectFalse(leaf.isNone());
            expectEq(i, leaf.getIndex());
        }
    }

    @Test
    void given_noElement_when_itsKindIsAsked_then_itHasNone()
    {
        final BinarySpacePartitionElement none = new BinarySpacePartitionElement();
        expectTrue(none.isNone());
        expectFalse(none.isNode());
        expectFalse(none.isLeaf());
    }

    @Test
    void given_theSameIndex_when_aNodeAndALeafAreCompared_then_theyAreDifferent()
    {
        final BinarySpacePartitionElement node = BinarySpacePartitionElement.ofNode(4);
        expectTrue(node.equals(BinarySpacePartitionElement.ofNode(4)));
        expectFalse(node.equals(BinarySpacePartitionElement.ofNode(5)));
        expectFalse(node.equals(BinarySpacePartitionElement.ofLeaf(4)));
        expectFalse(node.equals(new BinarySpacePartitionElement()));
        expectTrue(new BinarySpacePartitionElement().equals(new BinarySpacePartitionElement()));
    }

    @Test
    void given_equalElements_when_theyAreKeysOfATable_then_theyAreTheSameKey()
    {
        // 1. Arrange
        final HashMap<Object, String> names = new HashMap<>();

        // 2. Action
        names.put(BinarySpacePartitionElement.ofNode(4), "node");
        names.put(BinarySpacePartitionElement.ofLeaf(4), "leaf");
        names.put(new BinarySpacePartitionElement(), "none");

        // 3. Assert
        expectEq("node", names.get(BinarySpacePartitionElement.ofNode(4)));
        expectEq("leaf", names.get(BinarySpacePartitionElement.ofLeaf(4)));
        expectEq("none", names.get(new BinarySpacePartitionElement()));
        expectEq(null, names.get(BinarySpacePartitionElement.ofNode(5)));
        final BinarySpacePartitionElement missing = null;
        final Object anotherKind = "node";
        final Object anotherNode = BinarySpacePartitionElement.ofNode(5);
        expectFalse(BinarySpacePartitionElement.ofNode(4).equals(missing));
        expectFalse(BinarySpacePartitionElement.ofNode(4).equals(anotherKind));
        expectFalse(BinarySpacePartitionElement.ofNode(4).equals(anotherNode));
    }
}
