// Port of java/base/src/test/vsdk/toolkit/render/visualAnalytics/PercentageWheelWidgetPainterTest.java
import { describe, expect, it } from "vitest";
import { PercentageWheelWidget } from "vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidget.js";
import { VisualDoubleVariable } from "vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariable.js";
import { VisualVariableSet } from "vsdk/toolkit/gui/visualAnalytics/VisualVariableSet.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";
import type { InputGizmo2DPainter } from "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.js";
import { PercentageWheelWidgetPainter } from "vsdk/toolkit/render/visualAnalytics/PercentageWheelWidgetPainter.js";

const EPS = 1.0e-9;

/**
Measures each character as wide as its font size, except the "W", twice
as wide.
*/
const MEASURER: InputGizmo2DPainter.TextMeasurer = {
    getTextWidth: (text: string, fontSize: number): number => (text === "W" ? 2 * fontSize : fontSize),
    getTextHeight: (fontSize: number): number => fontSize,
};

function createWidget(): PercentageWheelWidget {
    const dataset = new VisualVariableSet();
    const names = ["AW", "B", "C", "D"];
    const values = [0.5, 1.5, -1.0, 0.25];

    for (let i = 0; i < names.length; i++) {
        const v = new VisualDoubleVariable();
        v.setName(names[i]!);
        v.setDescription("Line one\nLine two");
        v.setCurrentValue(values[i]!);
        dataset.getDoubles().add(v);
    }
    return new PercentageWheelWidget(dataset);
}

function radius(p: Gizmo3DDrawList.Primitive, vertex: number): number {
    return Math.hypot(p.getVertex(vertex).x(), p.getVertex(vertex).y());
}

function expectNear(actual: number, expected: number): void {
    expect(Math.abs(actual - expected)).toBeLessThan(EPS);
}

/**
Exercises the presentation of a percentage wheel of four variables.
*/
describe("PercentageWheelWidgetPainterTest", () => {
    it("given_wheel_when_painted_then_hasItsLayersInOrder", () => {
        // 1. Arrange
        const widget = createWidget();
        const list = new Gizmo3DDrawList();

        widget.setSelectedSector(1);
        widget.setHighligtedSector(2);

        // Action
        PercentageWheelWidgetPainter.paintWheel(list, widget);

        // Assert
        // 4 borders, 4 backgrounds, 4 values, the scale circles, the track
        // and the separators
        const p = list.getPrimitives();
        expect(p).toHaveLength(4 + 4 + 4 + 1 + 1 + 1);
        const border = p[0]!;
        expect(border.getKind()).toBe(Gizmo3DDrawList.Kind.TRIANGLE_STRIP);
        expect(border.getColor(0).distance(widget.getBorderBackgroundColor())).toBe(0);
        expect(p[1]!.getColor(0).distance(widget.getBorderSelectedColor())).toBe(0);
        expect(p[2]!.getColor(0).distance(widget.getBorderHighlightedColor())).toBe(0);
        expectNear(radius(border, 0), widget.getOuterRadius());
        expectNear(radius(border, 1), widget.getOuterRadius() + widget.getBorderWidth());
        // A sector of 90 degrees, in steps of 360/160 degrees
        expect(border.getNumberOfVertices()).toBe(2 * 41);
        expect(p[4]!.getColor(0).distance(widget.getWheelBackgroundColor())).toBe(0);
        expectNear(radius(p[4]!, 0), 0);
        // The values are clamped to [0, 1]
        const ring = widget.getOuterRadius() - widget.getInnerRadius();
        expectNear(radius(p[8]!, 1), widget.getInnerRadius() + 0.5 * ring);
        expectNear(radius(p[9]!, 1), widget.getOuterRadius());
        expectNear(radius(p[10]!, 1), widget.getInnerRadius());
        expect(p[9]!.getColor(0).distance(widget.getSelectedSectorColor())).toBe(0);
        expect(p[10]!.getColor(0).distance(widget.getHighlightedSectorColor())).toBe(0);
        // 10 circles of 160 segments
        const circles = p[12]!;
        expect(circles.getKind()).toBe(Gizmo3DDrawList.Kind.LINES);
        expect(circles.getNumberOfVertices()).toBe(10 * 160 * 2);
        expect(circles.getColor(0).distance(widget.getTrackLineColor())).toBe(0);
        expect(p[13]!.getColor(0).distance(widget.getSectorLineColor())).toBe(0);
        const separators = p[14]!;
        expect(separators.getNumberOfVertices()).toBe(2 * 4);
        expectNear(radius(separators, 0), widget.getInnerRadius());
    });

    it("given_names_when_sectorTextsLaidOut_then_eachCharacterTakesItsPartOfTheSector", () => {
        // 1. Arrange
        const widget = createWidget();

        // Action
        const texts = PercentageWheelWidgetPainter.layoutSectorTexts(widget, MEASURER);

        // Assert
        expect(texts).toHaveLength(5);
        const a = texts[0]!;
        const w = texts[1]!;
        const r = widget.getOuterRadius() + widget.getBorderWidth() / 3;
        expect(a.getText()).toBe("A");
        expect(a.isBig()).toBe(false);
        expect(a.getColor().distance(PercentageWheelWidgetPainter.SECTOR_TEXT_COLOR)).toBe(0);
        expectNear(a.getScale(), widget.getBorderWidth() * 0.8);
        // The first sector ends at 90 degrees; "A" takes a third of it
        expectNear(a.getRotation(), 0);
        expectNear(a.getX(), 0);
        expectNear(a.getY(), r);
        expectNear(w.getRotation(), 30);
        expectNear(texts[2]!.getRotation(), -90);
    });

    it("given_selection_when_titleLaidOut_then_isTheDefaultTitleOrTheValueAndDescription", () => {
        // 1. Arrange
        const widget = createWidget();

        // Action
        const unselected = PercentageWheelWidgetPainter.layoutTitle(widget);
        widget.setSelectedSector(0);
        const selected = PercentageWheelWidgetPainter.layoutTitle(widget);

        // Assert
        const scale = 0.1 * widget.getInnerRadius();
        expect(unselected).toHaveLength(1);
        expect(unselected[0]!.getText()).toBe(widget.getDefaultTitle());
        expect(unselected[0]!.isBig()).toBe(true);
        expectNear(unselected[0]!.getScale(), scale);
        expect(selected).toHaveLength(3);
        expect(selected[0]!.getText()).toBe("50.0%");
        expect(selected[1]!.getText()).toBe("Line one");
        expect(selected[2]!.getText()).toBe("Line two");
        expect(selected[1]!.isBig()).toBe(false);
        expectNear(selected[1]!.getScale(), scale * scale * 2);
        // The lines are placed relative to the value, in its scale
        expectNear(selected[1]!.getY() - selected[2]!.getY(), scale * 0.05);
    });
});
