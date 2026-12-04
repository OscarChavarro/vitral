import { describe, expect, it } from "vitest";
import { BinaryTreeNode } from "vsdk/toolkit/common/dataStructures/BinaryTreeNode.js";

describe("BinaryTreeNodeTest", () => {
    it("keeps child and sibling links", () => {
        // Action
        const parent = new BinaryTreeNode("parent"),
            child = new BinaryTreeNode("child"),
            sibling = new BinaryTreeNode("sibling");
        parent.setChild(child);
        child.setSibling(sibling);

        // Assert
        expect(parent.getChild()?.getSibling()?.getData()).toBe("sibling");
    });
});
