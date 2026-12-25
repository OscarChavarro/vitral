import { ColorRgb } from "../../common/color/ColorRgb.js";
import type { RGBColorPalette } from "../../media/palette/RGBColorPalette.js";
import type { DoomColorMap } from "../../media/doom/DoomColorMap.js";
import { RGBColorPalettePainter } from "../RGBColorPalettePainter.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";

/**
Port of `vsdk.toolkit.render.doom.DoomColorMapPainter`.

Presents a `DoomColorMap` as 2D overlay primitives (see `Gizmo2DDrawList`),
for a HUD over a viewport: the bar of a palette A (`RGBColorPalettePainter`)
and, at its right, the bar of the palette B that the map gives
(`DoomColorMap.remap`), with "A", a hollow arrow and "B" over them. Band i of
B is the color of A at the index that the map gives to i: the color that the
Doom engine draws for a texel i under the light of the map. Both bars take
the height of the bar of a palette, and B stands where that bar stands.

The backends that draw the list are the `DoomColorMapRenderer`s of each
adapter (`WebGLDoomColorMapRenderer`...).
*/
export class DoomColorMapPainter {
    public static readonly BAR_GAP = 48;
    public static readonly FONT_SIZE = RGBColorPalettePainter.FONT_SIZE;
    public static readonly ARROW_LENGTH = 28.0;
    public static readonly ARROW_HEAD_LENGTH = 10.0;
    public static readonly ARROW_HEAD_HALF_HEIGHT = 7.0;
    public static readonly ARROW_SHAFT_HALF_HEIGHT = 3.0;
    public static readonly ARROW_LINE_WIDTH = 2.0;
    private static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);

    private constructor() {}

    /**
    Adds the bars of a palette and of the palette that a map gives it.
    @param outRef list that receives the primitives, in pixels of the viewport
    from its upper left corner
    @param originalRef the palette A (one of PLAYPAL)
    @param map the light map applied to it
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    /// BORROW: `outRef`, `originalRef`: valid during the call
    public static paint(
        outRef: Gizmo2DDrawList,
        originalRef: RGBColorPalette,
        map: DoomColorMap,
        viewportWidth: number,
        viewportHeight: number,
    ): void {
        const self = DoomColorMapPainter;
        if (originalRef.size() <= 0) {
            return;
        }
        const barHeight = RGBColorPalettePainter.getBarHeight(viewportHeight);
        const barWidth = RGBColorPalettePainter.getBarWidth(viewportHeight);
        const top = (viewportHeight - barHeight) / 2.0;
        const rightLeft = viewportWidth - RGBColorPalettePainter.RIGHT_MARGIN - barWidth;
        const leftLeft = rightLeft - self.BAR_GAP - barWidth;

        RGBColorPalettePainter.paintBar(outRef, originalRef, leftLeft, top, barWidth, barHeight);
        RGBColorPalettePainter.paintBar(outRef, map.remap(originalRef), rightLeft, top, barWidth, barHeight);
        const y = top / 2.0;
        const leftCenter = leftLeft + barWidth / 2.0;
        const rightCenter = rightLeft + barWidth / 2.0;
        outRef.addOverlayLabel(leftCenter, y, "A", self.WHITE, self.FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
        outRef.addOverlayLabel(rightCenter, y, "B", self.WHITE, self.FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
        self.addArrow(outRef, (leftCenter + rightCenter) / 2.0, y);
    }

    /** The outline of a hollow arrow that points to the right, centered at (x, y). */
    /// BORROW: `outRef`: valid during the call
    private static addArrow(outRef: Gizmo2DDrawList, x: number, y: number): void {
        const self = DoomColorMapPainter;
        const tail = x - self.ARROW_LENGTH / 2.0;
        const tip = x + self.ARROW_LENGTH / 2.0;
        const neck = tip - self.ARROW_HEAD_LENGTH;
        const xs = [tail, neck, neck, tip, neck, neck, tail];
        const ys = [
            y - self.ARROW_SHAFT_HALF_HEIGHT,
            y - self.ARROW_SHAFT_HALF_HEIGHT,
            y - self.ARROW_HEAD_HALF_HEIGHT,
            y,
            y + self.ARROW_HEAD_HALF_HEIGHT,
            y + self.ARROW_SHAFT_HALF_HEIGHT,
            y + self.ARROW_SHAFT_HALF_HEIGHT,
        ];
        for (let i = 0; i < xs.length; i++) {
            const next = (i + 1) % xs.length;
            outRef.addOverlayLine(xs[i]!, ys[i]!, xs[next]!, ys[next]!, self.WHITE, self.ARROW_LINE_WIDTH);
        }
    }
}
