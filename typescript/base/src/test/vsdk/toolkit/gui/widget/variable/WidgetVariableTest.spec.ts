import { describe, expect, it } from "vitest";
import { UnsupportedOperationException } from "java/lang/UnsupportedOperationException.js";
import { WidgetBooleanVariable } from "vsdk/toolkit/gui/widget/variable/WidgetBooleanVariable.js";
import { WidgetColorRgbVariable } from "vsdk/toolkit/gui/widget/variable/WidgetColorRgbVariable.js";
import { WidgetDoubleVariable } from "vsdk/toolkit/gui/widget/variable/WidgetDoubleVariable.js";
import { WidgetIntegerVariable } from "vsdk/toolkit/gui/widget/variable/WidgetIntegerVariable.js";
import { WidgetStringVariable } from "vsdk/toolkit/gui/widget/variable/WidgetStringVariable.js";
import type { WidgetVariable } from "vsdk/toolkit/gui/widget/variable/WidgetVariable.js";
import { WidgetVector3DVariable } from "vsdk/toolkit/gui/widget/variable/WidgetVector3DVariable.js";
import { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/widget/variable/WidgetVariableTest.java`.
The variables of a dialog, with their types and their ranges of valid values.
*/
describe("WidgetVariableTest", () => {
    it("given_variablesOfEachType_when_created_then_haveTheirTypesAndDefaultRanges", () => {
        // 1. Arrange
        const variables: WidgetVariable[] = [
            new WidgetBooleanVariable(),
            new WidgetIntegerVariable(),
            new WidgetDoubleVariable(),
            new WidgetStringVariable(),
            new WidgetColorRgbVariable(),
            new WidgetVector3DVariable(),
        ];
        const types = ["Boolean", "Integer", "Double", "String", "ColorRgb", "Vector3Dd"];
        const ranges = [
            "false, true",
            "(-INF, INF)",
            "(-INF, INF)",
            "",
            "<[0.0, 1.0], [0.0, 1.0], [0.0, 1.0]>",
            "<(-INF, INF), (-INF, INF), (-INF, INF)>",
        ];

        for (let i = 0; i < variables.length; i++) {
            // Action / Assert
            expect(variables[i]!.getType()).toBe(types[i]);
            expect(variables[i]!.getValidRange(), types[i]).toBe(ranges[i]);
            expect(variables[i]!.getName()).toBe("");
            expect(variables[i]!.getInitialvalue()).toBe("");
        }
    });

    it("given_variablesOfEachType_when_settingTheirRanges_then_keepThemButTheBoolean", () => {
        // 1. Arrange
        const variables: WidgetVariable[] = [
            new WidgetIntegerVariable(),
            new WidgetDoubleVariable(),
            new WidgetStringVariable(),
            new WidgetColorRgbVariable(),
            new WidgetVector3DVariable(),
        ];
        const flag = new WidgetBooleanVariable();

        for (const variable of variables) {
            // Action
            variable.setValidRange("[0, 10]");

            // Assert
            expect(variable.getValidRange(), variable.getType()).toBe("[0, 10]");
        }
        // The range of a boolean is fixed
        expect(() => flag.setValidRange("[0, 1]")).toThrow(UnsupportedOperationException);
    });

    it("given_variable_when_printingIt_then_givesItsTypeNameValueAndRange", () => {
        // 1. Arrange
        const radius = new WidgetDoubleVariable();
        radius.setName("sphere.radius");
        radius.setInitialvalue("5.0");
        radius.setValidRange("[0, INF)");

        // Action
        const text = radius.toString();

        // Assert
        expect(text).toBe(
            "VARIABLE:\n" +
                "     TYPE: Double\n" +
                "     NAME: sphere.radius\n" +
                "     INITIAL_VALUE: 5.0\n" +
                "     VALID_RANGE: [0, INF)\n",
        );
    });

    it("given_booleanVariable_when_settingItsImages_then_keepsOneByState", () => {
        // 1. Arrange
        const flag = new WidgetBooleanVariable();
        const on = new RGBImageUncompressed();
        const off = new RGBImageUncompressed();

        // Action
        flag.setImageForTrueState(on);
        flag.setImageForFalseState(off);

        // Assert
        expect(flag.getImageForTrueState()).toBe(on);
        expect(flag.getImageForFalseState()).toBe(off);
    });
});
