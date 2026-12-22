// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomColorMapPainterTest.java
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { RGBColorPalette } from "vsdk/toolkit/media/palette/RGBColorPalette.js";
import { DoomColorMap } from "vsdk/toolkit/media/doom/DoomColorMap.js";
import { DoomColorMapPainter } from "vsdk/toolkit/render/doom/DoomColorMapPainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";

const EPS = 1.0e-9;
const WIDTH = 1000;
const HEIGHT = 500;
const RED = new ColorRgb(1, 0, 0);
const GREEN = new ColorRgb(0, 1, 0);
const BLUE = new ColorRgb(0, 0, 1);
const WHITE = new ColorRgb(1, 1, 1);

function createPalette(): RGBColorPalette {
    const palette = new RGBColorPalette();
    palette.init(4);
    palette.setColorAt(0, RED);
    palette.setColorAt(1, GREEN);
    palette.setColorAt(2, BLUE);
    palette.setColorAt(3, WHITE);
    return palette;
}

/** A map that darkens every color to the next one, and the last to the first. */
function createMap(): DoomColorMap {
    return new DoomColorMap(new Uint8Array([1, 2, 3, 0]));
}

function expectNear(actual: number, expected: number): void {
    expect(Math.abs(actual - expected)).toBeLessThanOrEqual(EPS);
}

function expectColor(actual: ColorRgb | null, expected: ColorRgb): void {
    expect([actual?.getR(), actual?.getG(), actual?.getB()]).toEqual([
        expected.getR(),
        expected.getG(),
        expected.getB(),
    ]);
}

/**
The HUD of a light map over a viewport of 1000 x 500 pixels, for a palette of
4 colors: both bars are 400 pixels high from y = 50 and 24 pixels wide, A from
x = 856 and B from x = 928, and each band is 100 pixels high.
*/
describe("DoomColorMapPainterTest", () => {
    it("given_paletteAndMap_when_remapped_then_eachColorTakesTheColorOfItsIndex", () => {
        // 1. Arrange
        const palette = createPalette();

        // Action
        const remapped = createMap().remap(palette);

        // Assert
        expect(remapped.size()).toBe(4);
        expectColor(remapped.getColorAt(0), GREEN);
        expectColor(remapped.getColorAt(1), BLUE);
        expectColor(remapped.getColorAt(2), WHITE);
        expectColor(remapped.getColorAt(3), RED);
        expectColor(palette.getColorAt(0), RED);
    });

    it("given_paletteAndMap_when_painted_then_barsAOfThePaletteAndBOfTheMap", () => {
        // 1. Arrange
        const list = new Gizmo2DDrawList();

        // Action
        DoomColorMapPainter.paint(list, createPalette(), createMap(), WIDTH, HEIGHT);

        // Assert
        const primitives = list.getPrimitivesInDrawingOrder();
        expect(primitives).toHaveLength(2 * (4 + 4) + 2 + 7);
        const firstOfA = primitives[0]!;
        expectNear(firstOfA.getX(0), 856);
        expectNear(firstOfA.getY(0), 50);
        expectColor(firstOfA.getColor(), RED);
        const firstOfB = primitives[8]!;
        expectNear(firstOfB.getX(0), 928);
        expectColor(firstOfB.getColor(), GREEN);
        const a = primitives[16]!;
        expect(a.getText()).toBe("A");
        expectNear(a.getX(0), 868);
        expectNear(a.getY(0), 25);
        const b = primitives[17]!;
        expect(b.getText()).toBe("B");
        expectNear(b.getX(0), 940);
        const arrowTail = primitives[18]!;
        expect(arrowTail.getKind()).toBe(Gizmo2DDrawList.Kind.LINE);
        expectNear(arrowTail.getX(0), 890);
        expectNear(arrowTail.getY(0), 22);
        const arrowTip = primitives[21]!;
        expectNear(arrowTip.getX(0), 918);
        expectNear(arrowTip.getY(0), 25);
    });

    it("given_emptyPalette_when_painted_then_nothing", () => {
        // 1. Arrange
        const palette = new RGBColorPalette();
        palette.init(0);
        const list = new Gizmo2DDrawList();

        // Action
        DoomColorMapPainter.paint(list, palette, createMap(), WIDTH, HEIGHT);

        // Assert
        expect(list.isEmpty()).toBe(true);
    });
});
