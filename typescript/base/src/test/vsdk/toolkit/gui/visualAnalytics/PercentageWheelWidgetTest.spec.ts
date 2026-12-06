import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/common/linealAlgebra/Vector3Dd.js";
import { PercentageWheelWidget } from "vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidget.js";
import { VisualVariableSet } from "vsdk/toolkit/gui/visualAnalytics/VisualVariableSet.js";

/**
Translation of
`java/base/src/test/vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetTest.java`.
The geometry, selection and colors of a percentage wheel.
*/

const EPSILON = 1.0e-12;

describe("PercentageWheelWidgetTest", () => {
    it("given_newWheel_when_created_then_hasTheDefaultGeometryAndNoSelection", () => {
        // 1. Arrange
        const dataset = new VisualVariableSet();

        // Action
        const wheel = new PercentageWheelWidget(dataset);

        // Assert
        expect(wheel.getDataset()).toBe(dataset);
        expect(Math.abs(wheel.getInnerRadius() - 0.2)).toBeLessThanOrEqual(EPSILON);
        expect(Math.abs(wheel.getBorderWidth() - 0.07)).toBeLessThanOrEqual(EPSILON);
        expect(Math.abs(wheel.getOuterRadius() - 0.93)).toBeLessThanOrEqual(EPSILON);
        expect(wheel.getAproximationSteps()).toBe(160.0);
        expect(wheel.getScale()).toBe(1.0);
        expect(wheel.getPosition().x()).toBe(0.0);
        expect(wheel.getPosition().y()).toBe(0.0);
        expect(wheel.getPosition().z()).toBe(0.0);
        expect(wheel.getSelectedSector()).toBe(-1);
        expect(wheel.getHighligtedSector()).toBe(-1);
        expect(wheel.getDefaultTitle()).toBe("Select Issue");
        expect(wheel.getSectorForegroundColor().getR()).toBe(1.0);
        expect(wheel.getSectorForegroundColor().getG()).toBe(1.0);
        expect(wheel.getSectorForegroundColor().getB()).toBe(0.0);
        expect(Math.abs(wheel.getWheelBackgroundColor().getR() - 43.0 / 256.0))
            .toBeLessThanOrEqual(EPSILON);
    });

    it("given_changedWheel_when_readingIt_then_givesTheNewValues", () => {
        // 1. Arrange
        const wheel = new PercentageWheelWidget(new VisualVariableSet());
        const other = new VisualVariableSet();
        const colors: ColorRgb[] = [];
        for (let i = 0; i < 9; i++) {
            colors.push(new ColorRgb(i / 10.0, 0, 0));
        }

        // Action
        wheel.setDataset(other);
        wheel.setInnerRadius(0.1);
        wheel.setOuterRadius(0.8);
        wheel.setBorderWidth(0.05);
        wheel.setAproximationSteps(80);
        wheel.setPosition(new Vector3Dd(1, 2, 3));
        wheel.setScale(2.0);
        wheel.setSelectedSector(3);
        wheel.setHighligtedSector(4);
        wheel.setDefaultTitle("Issues");
        wheel.setBorderBackgroundColor(colors[0]!);
        wheel.setBorderSelectedColor(colors[1]!);
        wheel.setBorderHighlightedColor(colors[2]!);
        wheel.setSectorForegroundColor(colors[3]!);
        wheel.setSectorLineColor(colors[4]!);
        wheel.setWheelBackgroundColor(colors[5]!);
        wheel.setTrackLineColor(colors[6]!);
        wheel.setSelectedSectorColor(colors[7]!);
        wheel.setHighlightedSectorColor(colors[8]!);

        // Assert
        expect(wheel.getDataset()).toBe(other);
        expect(wheel.getInnerRadius()).toBe(0.1);
        expect(wheel.getOuterRadius()).toBe(0.8);
        expect(wheel.getBorderWidth()).toBe(0.05);
        expect(wheel.getAproximationSteps()).toBe(80.0);
        expect(wheel.getPosition().z()).toBe(3.0);
        expect(wheel.getScale()).toBe(2.0);
        expect(wheel.getSelectedSector()).toBe(3);
        expect(wheel.getHighligtedSector()).toBe(4);
        expect(wheel.getDefaultTitle()).toBe("Issues");
        expect(wheel.getBorderBackgroundColor()).toBe(colors[0]);
        expect(wheel.getBorderSelectedColor()).toBe(colors[1]);
        expect(wheel.getBorderHighlightedColor()).toBe(colors[2]);
        expect(wheel.getSectorForegroundColor()).toBe(colors[3]);
        expect(wheel.getSectorLineColor()).toBe(colors[4]);
        expect(wheel.getWheelBackgroundColor()).toBe(colors[5]);
        expect(wheel.getTrackLineColor()).toBe(colors[6]);
        expect(wheel.getSelectedSectorColor()).toBe(colors[7]);
        expect(wheel.getHighlightedSectorColor()).toBe(colors[8]);
    });
});
