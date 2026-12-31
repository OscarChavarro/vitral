// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElementTest.cpp
import { describe, it } from "vitest";
import { BinarySpacePartitionElement } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.js";
import { expectEq, expectFalse, expectTrue } from "../../../../GTestAssertions.js";

describe("BinarySpacePartitionElementTest", () => {
    it("given_indices_when_elementsAreMade_then_theirKindAndIndexAreKept", () => {
        for (let i = 0; i < 3; i++) {
            const node = BinarySpacePartitionElement.ofNode(i);
            expectTrue(node.isNode());
            expectFalse(node.isLeaf());
            expectFalse(node.isNone());
            expectEq(i, node.getIndex());

            const leaf = BinarySpacePartitionElement.ofLeaf(i);
            expectTrue(leaf.isLeaf());
            expectFalse(leaf.isNode());
            expectFalse(leaf.isNone());
            expectEq(i, leaf.getIndex());
        }
    });

    it("given_noElement_when_itsKindIsAsked_then_itHasNone", () => {
        const none = new BinarySpacePartitionElement();
        expectTrue(none.isNone());
        expectFalse(none.isNode());
        expectFalse(none.isLeaf());
    });

    it("given_theSameIndex_when_aNodeAndALeafAreCompared_then_theyAreDifferent", () => {
        const node = BinarySpacePartitionElement.ofNode(4);
        expectTrue(node.equals(BinarySpacePartitionElement.ofNode(4)));
        expectFalse(node.equals(BinarySpacePartitionElement.ofNode(5)));
        expectFalse(node.equals(BinarySpacePartitionElement.ofLeaf(4)));
        expectFalse(node.equals(new BinarySpacePartitionElement()));
        expectTrue(new BinarySpacePartitionElement().equals(new BinarySpacePartitionElement()));
    });
});
