import { describe, expect, it } from "vitest";
import { VisualDoubleVariable } from "vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariable.js";
import { VisualVariableSet } from "vsdk/toolkit/gui/visualAnalytics/VisualVariableSet.js";

/**
Translation of
`java/base/src/test/vsdk/toolkit/gui/visualAnalytics/VisualVariableSetTest.java`.
The container of the variables shown by a visual analytics widget.
*/
describe("VisualVariableSetTest", () => {
    it("given_newSet_when_addingVariables_then_keepsThemInOrder", () => {
        // 1. Arrange
        const set = new VisualVariableSet();
        const first = new VisualDoubleVariable();
        const second = new VisualDoubleVariable();

        // Action
        const wasEmpty = set.getDoubles().isEmpty();
        set.getDoubles().add(first);
        set.getDoubles().add(second);

        // Assert
        expect(wasEmpty).toBe(true);
        expect(set.getDoubles().size()).toBe(2);
        expect(set.getDoubles().get(0)).toBe(first);
        expect(set.getDoubles().get(1)).toBe(second);
    });
});
