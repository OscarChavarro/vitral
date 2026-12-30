// Translation of cpp/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomBspNodeTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { Bounds2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspNode } from "vsdk/toolkit/environment/geometry/doom/DoomBspNode.js";

/**
The C++ `operator==` of Vector2Di and Bounds2Di is their `equals`.
*/
describe("DoomBspNodeTest", () => {
    it("ChildrenAndBoundsBySide", () => {
        // Arrange
        const right = new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(10, 20));
        const left = new Bounds2Di(new Vector2Di(-10, 0), new Vector2Di(0, 20));
        const node = new DoomBspNode(
            new Vector2Di(0, 0),
            new Vector2Di(0, 20),
            right,
            left,
            3,
            7 | DoomBspNode.LEAF_FLAG,
        );

        // Assert
        expectEq(node.getChild(0), 3);
        expectEq(node.getChild(1), 0x8007);
        expectTrue(node.getBounds(0).equals(right));
        expectTrue(node.getBounds(1).equals(left));
        expectTrue(node.getPartitionDirection().equals(new Vector2Di(0, 20)));
    });

    it("SubSectorFlag", () => {
        // Assert
        expectFalse(DoomBspNode.isLeaf(3));
        expectEq(DoomBspNode.indexOf(3), 3);
        expectTrue(DoomBspNode.isLeaf(0x8007));
        expectEq(DoomBspNode.indexOf(0x8007), 7);
        expectTrue(DoomBspNode.isLeaf(0xffff));
        expectEq(DoomBspNode.indexOf(0xffff), 0x7fff);
    });
});
