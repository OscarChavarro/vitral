import { ColorRgb } from "../common/color/ColorRgb.js";
import type { RGBColorPalette } from "../media/palette/RGBColorPalette.js";
import { Gizmo2DDrawList } from "./gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "./gizmo/InputGizmo2DPainter.js";

/**
Port of `vsdk.toolkit.render.RGBColorPalettePainter`.

Presents an `RGBColorPalette` as 2D overlay primitives (see
`Gizmo2DDrawList`), for a HUD over a viewport: a vertical bar made of one
horizontal band per color, from the first color at the top to the last one
at the bottom, framed by a white rectangle, with the name of the palette
over it. The bar takes `HEIGHT_FRACTION` of the height of the viewport and
stands near its right edge. When a color is selected, two white triangles at
the sides of the bar point to its band, and its code (`#RRGGBB`, see
`colorCode`) is written at the left of the left triangle: the color is
shown inside the palette that gives it its meaning.

The backends that draw the list are the `RGBColorPaletteRenderer`s of each
adapter (`WebGLRGBColorPaletteRenderer`...), as `AwtRGBColorPaletteRenderer`
is the AWT presentation of a palette.
*/
export class RGBColorPalettePainter {
    public static readonly HEIGHT_FRACTION = 0.8;
    public static readonly MINIMUM_BAR_WIDTH = 24;
    public static readonly BAR_WIDTH_FRACTION = 0.04;
    public static readonly RIGHT_MARGIN = 48;
    public static readonly BORDER_GAP = 2;
    public static readonly BORDER_WIDTH = 2.0;
    public static readonly TRIANGLE_SIZE = 12;
    public static readonly TRIANGLE_GAP = 4;
    public static readonly FONT_SIZE = 20;
    public static readonly CODE_GAP = 6;
    private static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static readonly BLACK = new ColorRgb(0.0, 0.0, 0.0);

    private constructor() {}

    /**
    Adds the bar of a palette to a list (nothing for an empty palette).
    @param outRef list that receives the primitives, in pixels of the viewport
    from its upper left corner
    @param paletteRef the palette to present
    @param name the name written over the bar, such as `"palette[0]"`
    @param selectedColor the index of the color the triangles point to, or
    -1 for none
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param measurer measures the code of the selected color as the backend
    draws it, to end it beside the left triangle
    */
    /// BORROW: `outRef`, `paletteRef`: valid during the call
    public static paint(
        outRef: Gizmo2DDrawList,
        paletteRef: RGBColorPalette,
        name: string,
        selectedColor: number,
        viewportWidth: number,
        viewportHeight: number,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const self = RGBColorPalettePainter;
        const count = paletteRef.size();
        if (count <= 0) {
            return;
        }
        const barHeight = self.getBarHeight(viewportHeight);
        const barWidth = self.getBarWidth(viewportHeight);
        const top = (viewportHeight - barHeight) / 2.0;
        const left = viewportWidth - self.RIGHT_MARGIN - barWidth;
        const band = barHeight / count;

        self.paintBar(outRef, paletteRef, left, top, barWidth, barHeight);
        const selected = selectedColor >= 0 && selectedColor < count;
        const y = top + (selectedColor + 0.5) * band;
        if (selected) {
            self.addPointers(outRef, left, barWidth, y);
        }
        outRef.addOverlayLabel(
            left + barWidth / 2.0,
            top / 2.0,
            name,
            self.WHITE,
            self.FONT_SIZE,
            Gizmo2DDrawList.Alignment.CENTER,
        );
        if (selected) {
            const code = self.colorCode(paletteRef.getColorAt(selectedColor) ?? self.BLACK);
            const right = left - self.BORDER_GAP - self.TRIANGLE_GAP - self.TRIANGLE_SIZE - self.CODE_GAP;
            outRef.addOverlayLabel(
                right - measurer.getTextWidth(code, self.FONT_SIZE) / 2.0,
                y,
                code,
                self.WHITE,
                self.FONT_SIZE,
                Gizmo2DDrawList.Alignment.CENTER,
            );
        }
    }

    /**
    @return the code of a color, `#RRGGBB`, with two uppercase hexadecimal
    digits for each component (from 0 to 1 in the color, 00 to FF in the code)
    */
    public static colorCode(color: ColorRgb): string {
        const self = RGBColorPalettePainter;
        return "#" + self.hexByte(color.getR()) + self.hexByte(color.getG()) + self.hexByte(color.getB());
    }

    private static hexByte(component: number): string {
        const value = Math.max(0, Math.min(255, Math.round(component * 255.0)));
        const digits = "0123456789ABCDEF";
        return digits.charAt(Math.floor(value / 16)) + digits.charAt(value % 16);
    }

    /** The white rectangle around the bar. */
    /** @return the height of the bar of a palette in a viewport */
    public static getBarHeight(viewportHeight: number): number {
        return viewportHeight * RGBColorPalettePainter.HEIGHT_FRACTION;
    }

    /** @return the width of the bar of a palette in a viewport */
    public static getBarWidth(viewportHeight: number): number {
        const self = RGBColorPalettePainter;
        return Math.max(self.MINIMUM_BAR_WIDTH, Math.round(viewportHeight * self.BAR_WIDTH_FRACTION));
    }

    /**
    Adds the bands of the colors of a palette, from the first one at the top,
    and the white frame around them (nothing for an empty palette).
    @param outRef list that receives the primitives
    @param paletteRef the palette
    @param left left pixel of the bar
    @param top upper pixel of the bar
    @param barWidth width of the bar, in pixels
    @param barHeight height of the bar, in pixels
    */
    /// BORROW: `outRef`, `paletteRef`: valid during the call
    public static paintBar(
        outRef: Gizmo2DDrawList,
        paletteRef: RGBColorPalette,
        left: number,
        top: number,
        barWidth: number,
        barHeight: number,
    ): void {
        const self = RGBColorPalettePainter;
        const count = paletteRef.size();
        if (count <= 0) {
            return;
        }
        const band = barHeight / count;
        for (let i = 0; i < count; i++) {
            const y0 = Math.round(top + i * band);
            const y1 = Math.round(top + (i + 1) * band);
            const color = paletteRef.getColorAt(i);
            outRef.addOverlayRectangle(left, y0, barWidth, Math.max(1, y1 - y0), color ?? self.BLACK);
        }
        self.addFrame(
            outRef,
            left - self.BORDER_GAP,
            top - self.BORDER_GAP,
            barWidth + 2 * self.BORDER_GAP,
            barHeight + 2 * self.BORDER_GAP,
        );
    }

    /// BORROW: `outRef`: valid during the call
    private static addFrame(outRef: Gizmo2DDrawList, x: number, y: number, width: number, height: number): void {
        const self = RGBColorPalettePainter;
        const right = x + width;
        const bottom = y + height;
        outRef.addOverlayLine(x, y, right, y, self.WHITE, self.BORDER_WIDTH);
        outRef.addOverlayLine(right, y, right, bottom, self.WHITE, self.BORDER_WIDTH);
        outRef.addOverlayLine(right, bottom, x, bottom, self.WHITE, self.BORDER_WIDTH);
        outRef.addOverlayLine(x, bottom, x, y, self.WHITE, self.BORDER_WIDTH);
    }

    /** The two triangles at the sides of the bar, pointing to the height y. */
    /// BORROW: `outRef`: valid during the call
    private static addPointers(outRef: Gizmo2DDrawList, left: number, barWidth: number, y: number): void {
        const self = RGBColorPalettePainter;
        const half = self.TRIANGLE_SIZE / 2.0;
        const before = left - self.BORDER_GAP - self.TRIANGLE_GAP;
        const after = left + barWidth + self.BORDER_GAP + self.TRIANGLE_GAP;
        outRef.addPolygon(
            [before - self.TRIANGLE_SIZE, before, before - self.TRIANGLE_SIZE],
            [y - half, y, y + half],
            0.0,
            self.WHITE,
            1.0,
        );
        outRef.addPolygon(
            [after + self.TRIANGLE_SIZE, after, after + self.TRIANGLE_SIZE],
            [y - half, y, y + half],
            0.0,
            self.WHITE,
            1.0,
        );
    }
}
