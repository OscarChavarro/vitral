import { describe, expect, it } from "vitest";
import { UnsupportedOperationException } from "java/lang/UnsupportedOperationException.js";
import { DialogTreeNode } from "vsdk/toolkit/gui/dialog/components/DialogTreeNode.js";

/** Translation of `java/base/src/test/vsdk/toolkit/gui/dialog/components/DialogTreeNodeTest.java`. */
describe("DialogTreeNodeTest", () => {
    it("given_tree_when_addingNodes_then_keepsTheirLabelsIdentitiesAndChildren", () => {
        // 1. Arrange
        const element = { value: 7 };
        const root = new DialogTreeNode("Scene", null);
        const group = new DialogTreeNode("Lights", null);
        root.add(group);

        // Action
        group.add(new DialogTreeNode("Light 1", element));

        // Assert
        expect(root.getChildren().size()).toBe(1);
        const light = root.getChildren().get(0).getChildren().get(0);
        expect(light.getLabel()).toBe("Light 1");
        expect(light.getIdentity()).toBe(element);
        expect(root.getIdentity()).toBeNull();
        expect(group.toString()).toBe("Lights");
        expect(() => root.getChildren().add(group)).toThrow(UnsupportedOperationException);
    });
});
