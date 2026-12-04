import { describe, expect, it } from "vitest";
import { NAryTree } from "vsdk/toolkit/common/dataStructures/NAryTree.js";
import { _NAryTreeIntermediateNode } from "vsdk/toolkit/common/dataStructures/_NAryTreeIntermediateNode.js";
import { _NAryTreeLeafNode } from "vsdk/toolkit/common/dataStructures/_NAryTreeLeafNode.js";

describe("NAryTreeTest", () => {
    it("replaces children", () => {
        // 1. Arrange
        const t = new NAryTree<string>("root");
        t.addChild("root", "a");
        t.addChild("root", "b");
        const r = t.getRoot() as _NAryTreeIntermediateNode<string>,
            leaf = new _NAryTreeLeafNode("old");
        r.getChildren().push(leaf);

        // Action
        const isReplaced = r.replaceChild(leaf, new _NAryTreeLeafNode("new"));

        // Assert
        expect(isReplaced).toBe(true);
        expect((r.getChildren()[2] as _NAryTreeIntermediateNode<string>).getChildren()[0]?.getData()).toBe("new");
    });

    it("reports the children added to leaves", () => {
        // 1. Arrange
        const tree = new NAryTree<string>("root");

        // Action
        const isAddedToTheRoot = tree.addChild("root", "child");
        const isAddedToALeaf = tree.addChild("child", "grandchild");
        const isAddedToNothing = tree.addChild("unknown", "orphan");

        // Assert
        expect(isAddedToTheRoot).toBe(true);
        expect(isAddedToALeaf).toBe(true);
        expect(isAddedToNothing).toBe(false);
        const child = tree.searchNodeByContent("child") as _NAryTreeIntermediateNode<string>;
        expect(child.getChildren().map((node) => node.getData())).toEqual(["grandchild"]);
    });
});
