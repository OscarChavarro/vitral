// Port of java/base/src/test/vsdk/toolkit/render/RGBColorPalettePainterTest.java
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { RGBColorPalette } from "vsdk/toolkit/media/palette/RGBColorPalette.js";
import { RGBColorPalettePainter } from "vsdk/toolkit/render/RGBColorPalettePainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.js";

const EPS = 1.0e-9;
const WIDTH = 1000;
const HEIGHT = 500;
// Ten pixels per character, twenty of height
const MEASURER: InputGizmo2DPainter.TextMeasurer = {
    getTextWidth: (text: string): number => 10 * text.length,
    getTextHeight: (): number => 20,
};

function createPalette(): RGBColorPalette {
    const palette = new RGBColorPalette();

    palette.init(4);
    palette.setColorAt(2, new ColorRgb(1, 0, 0));
    return palette;
}

function expectNear(actual: number, expected: number): void {
    expect(Math.abs(actual - expected)).toBeLessThanOrEqual(EPS);
}

/**
The HUD bar of a palette of 4 colors over a viewport of 1000 x 500 pixels:
the bar is 400 pixels high from y = 50, 24 pixels wide from x = 928, and
each band is 100 pixels high.
*/
describe("RGBColorPalettePainterTest", () => {
    it("given_paletteWithoutSelection_when_painted_then_bandsFrameAndName", () => {
        // 1. Arrange
        const list = new Gizmo2DDrawList();

        // Action
        RGBColorPalettePainter.paint(list, createPalette(), "palette[0]", -1, WIDTH, HEIGHT, MEASURER);

        // Assert
        const primitives = list.getPrimitivesInDrawingOrder();
        expect(primitives).toHaveLength(4 + 4 + 1);
        const band = primitives[2]!;
        expect(band.getKind()).toBe(Gizmo2DDrawList.Kind.POLYGON);
        expectNear(band.getX(0), 928);
        expectNear(band.getY(0), 250);
        expectNear(band.getY(2), 350);
        expect(band.getColor().equals(new ColorRgb(1, 0, 0))).toBe(true);
        const frameTop = primitives[4]!;
        expect(frameTop.getKind()).toBe(Gizmo2DDrawList.Kind.LINE);
        expectNear(frameTop.getX(0), 926);
        expectNear(frameTop.getY(0), 48);
        const name = primitives[8]!;
        expect(name.getKind()).toBe(Gizmo2DDrawList.Kind.LABEL);
        expect(name.getText()).toBe("palette[0]");
        expectNear(name.getX(0), 940);
        expectNear(name.getY(0), 25);
    });

    it("given_selectedColor_when_painted_then_twoTrianglesPointToItsBand", () => {
        // 1. Arrange
        const list = new Gizmo2DDrawList();

        // Action
        RGBColorPalettePainter.paint(list, createPalette(), "palette[3]", 2, WIDTH, HEIGHT, MEASURER);

        // Assert
        const primitives = list.getPrimitivesInDrawingOrder();
        expect(primitives).toHaveLength(2 + 4 + 4 + 2);
        const before = primitives[0]!;
        expect(before.isOverlay()).toBe(false);
        expectNear(before.getX(1), 922);
        expectNear(before.getY(1), 300);
        const after = primitives[1]!;
        expectNear(after.getX(1), 958);
        expectNear(after.getY(1), 300);
        const code = primitives[11]!;
        expect(code.getText()).toBe("#FF0000");
        expectNear(code.getX(0), 869);
        expectNear(code.getY(0), 300);
    });

    it("given_colors_when_coded_then_twoUppercaseHexadecimalDigitsPerComponent", () => {
        // 1. Arrange
        const doomRed = new ColorRgb(171 / 255.0, 15 / 255.0, 0.0);

        // Action
        const code = RGBColorPalettePainter.colorCode(doomRed);

        // Assert
        expect(code).toBe("#AB0F00");
        expect(RGBColorPalettePainter.colorCode(new ColorRgb(1, 1, 1))).toBe("#FFFFFF");
        expect(RGBColorPalettePainter.colorCode(new ColorRgb(-0.5, 0.5, 2))).toBe("#0080FF");
    });

    it("given_colorOutOfThePalette_when_painted_then_noTriangles", () => {
        // 1. Arrange
        const list = new Gizmo2DDrawList();

        // Action
        RGBColorPalettePainter.paint(list, createPalette(), "palette[0]", 4, WIDTH, HEIGHT, MEASURER);

        // Assert
        expect(list.getPrimitivesInDrawingOrder()).toHaveLength(4 + 4 + 1);
    });

    it("given_emptyPalette_when_painted_then_nothing", () => {
        // 1. Arrange
        const palette = new RGBColorPalette();
        palette.init(0);
        const list = new Gizmo2DDrawList();

        // Action
        RGBColorPalettePainter.paint(list, palette, "palette[0]", 0, WIDTH, HEIGHT, MEASURER);

        // Assert
        expect(list.isEmpty()).toBe(true);
    });
});
