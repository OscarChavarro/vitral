import { describe, expect, it } from "vitest";
import { VisualDoubleVariable } from "vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariable.js";

/**
Translation of
`java/base/src/test/vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariableTest.java`.
A named value of the visual analytics widgets.
*/
describe("VisualDoubleVariableTest", () => {
    it("given_newVariable_when_created_then_hasNoNameAndIsZero", () => {
        // Action
        const variable = new VisualDoubleVariable();

        // Assert
        expect(variable.getName()).toBeNull();
        expect(variable.getDescription()).toBeNull();
        expect(variable.getCurrentValue()).toBe(0.0);
    });

    it("given_changedVariable_when_readingIt_then_givesTheNewValues", () => {
        // 1. Arrange
        const variable = new VisualDoubleVariable();

        // Action
        variable.setName("Water");
        variable.setDescription("Water consumption");
        variable.setCurrentValue(0.75);

        // Assert
        expect(variable.getName()).toBe("Water");
        expect(variable.getDescription()).toBe("Water consumption");
        expect(variable.getCurrentValue()).toBe(0.75);
    });
});
