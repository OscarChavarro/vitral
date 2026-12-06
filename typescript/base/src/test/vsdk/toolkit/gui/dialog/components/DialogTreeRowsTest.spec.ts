// Port of java/base/src/test/vsdk/toolkit/gui/dialog/components/DialogTreeRowsTest.java
import { describe, expect, it } from "vitest";
import { DialogTreeNode } from "vsdk/toolkit/gui/dialog/components/DialogTreeNode.js";
import { DialogTreeRows } from "vsdk/toolkit/gui/dialog/components/DialogTreeRows.js";

/**
Exercises the rows of the tree views drawn by their hosts.
*/
describe("DialogTreeRowsTest", () => {
    it("given_partlyExpandedTree_when_flattened_then_rowsOfExpandedNodesOnly", () => {
        // 1. Arrange
        const root = new DialogTreeNode("root", null);
        const scene = new DialogTreeNode("scene", null);
        const lights = new DialogTreeNode("lights", null);
        const body = new DialogTreeNode("body", null);
        const part = new DialogTreeNode("part", null);
        const light = new DialogTreeNode("light", null);
        root.add(scene);
        root.add(lights);
        scene.add(body);
        body.add(part);
        lights.add(light);
        const expanded = new Set<DialogTreeNode>();
        expanded.add(scene);
        expanded.add(body);

        // Action
        const rows = DialogTreeRows.flatten(root, expanded);

        // Assert
        expect(rows.map((r) => r.getNode().getLabel())).toEqual(["scene", "body", "part", "lights"]);
        expect(rows.map((r) => r.getDepth())).toEqual([0, 1, 2, 0]);
    });

    it("given_noRoot_when_flattened_then_noRows", () => {
        // 1. Arrange
        const expanded = new Set<DialogTreeNode>();

        // Action
        const rows = DialogTreeRows.flatten(null, expanded);

        // Assert
        expect(rows).toHaveLength(0);
    });
});
