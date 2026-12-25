import { ColorRgb } from "../../common/color/ColorRgb.js";
import type { DoomBspLineSegmentElevation } from "../../environment/scene/doom/DoomBspLineSegmentElevation.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";
import { DoomLineSideElevationPainter } from "./DoomLineSideElevationPainter.js";

/**
Port of `vsdk.toolkit.render.doom.DoomBspLineSegmentElevationPainter`.

Marks the span of a line segment of the BSP (DoomBspLineSegmentElevation) over the elevation of the side of its line,
which DoomLineSideElevationPainter places in the upper right corner of the HUD: the line segment is a part of that wall,
so it is shown inside the whole wall, with the textures of the side where the engine places them.

paintSpan adds, over what the adapter drew for the side: a dark veil over the parts of the wall that are not of the line
segment, a cyan line across the wall at each cut of the BSP (where another line segment of the side starts or ends),
the white frame of the span, and under the frame the name of the line segment with its offset and its length
(`seg[202]  offset 64, length 128`). The adapters draw the elevation of the side with their
`DoomLineSideElevationRenderer` and then this list with their `Gizmo2DDrawListRenderer`, in the
`DoomBspLineSegmentElevationRenderer` of each one (`WebGLDoomBspLineSegmentElevationRenderer`...).
*/
export class DoomBspLineSegmentElevationPainter {
    public static readonly SPAN_WIDTH = 4.0;
    public static readonly CUT_WIDTH = 2.0;
    /** The opacity of the veil over the rest of the side */
    public static readonly VEIL_OPACITY = 0.65;
    /** The distance from the frame to the name under it, in pixels */
    public static readonly NAME_GAP = 8;
    private static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static readonly CYAN = new ColorRgb(0.0, 1.0, 1.0);
    private static readonly BLACK = new ColorRgb(0.0, 0.0, 0.0);

    private constructor() {}

    /**
    The place of the span in the viewport: left, top, right and bottom, in pixels from its upper left corner
    */
    public static calculateSpanRectangle(
        elevation: DoomBspLineSegmentElevation,
        viewportWidth: number,
        viewportHeight: number,
    ): number[] {
        const side = elevation.getSide();
        const scale = DoomLineSideElevationPainter.getScale(side, viewportWidth, viewportHeight);
        const left = DoomLineSideElevationPainter.getLeft(side, viewportWidth, scale);
        const top = DoomLineSideElevationPainter.MARGIN + DoomLineSideElevationPainter.NAME_HEIGHT;
        return [
            left + elevation.getSpanStart() * scale,
            top,
            left + elevation.getSpanEnd() * scale,
            top + side.getHeight() * scale,
        ];
    }

    /**
    Adds the veil, the cuts, the frame of the span and the name of the line segment
    @param measurerRef measures the text as the backend draws it, to keep it in the viewport
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call
    public static paintSpan(
        outRef: Gizmo2DDrawList,
        elevation: DoomBspLineSegmentElevation,
        viewportWidth: number,
        viewportHeight: number,
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const self = DoomBspLineSegmentElevationPainter;
        const side = elevation.getSide();
        const scale = DoomLineSideElevationPainter.getScale(side, viewportWidth, viewportHeight);
        const left = DoomLineSideElevationPainter.getLeft(side, viewportWidth, scale);
        const right = left + side.getLength() * scale;
        const span = self.calculateSpanRectangle(elevation, viewportWidth, viewportHeight);
        const [spanLeft, spanTop, spanRight, spanBottom] = [span[0]!, span[1]!, span[2]!, span[3]!];

        self.addVeil(outRef, left, spanTop, spanLeft, spanBottom);
        self.addVeil(outRef, spanRight, spanTop, right, spanBottom);
        for (let i = 0; i < elevation.getCuts().size(); i++) {
            const x = left + elevation.getCuts().get(i) * scale;
            outRef.addOverlayLine(x, spanTop, x, spanBottom, self.CYAN, self.CUT_WIDTH);
        }
        outRef.addOverlayLine(spanLeft, spanTop, spanRight, spanTop, self.WHITE, self.SPAN_WIDTH);
        outRef.addOverlayLine(spanRight, spanTop, spanRight, spanBottom, self.WHITE, self.SPAN_WIDTH);
        outRef.addOverlayLine(spanRight, spanBottom, spanLeft, spanBottom, self.WHITE, self.SPAN_WIDTH);
        outRef.addOverlayLine(spanLeft, spanBottom, spanLeft, spanTop, self.WHITE, self.SPAN_WIDTH);

        const name = self.getName(elevation);
        const half = measurerRef.getTextWidth(name, DoomLineSideElevationPainter.FONT_SIZE) / 2.0;
        const center = (spanLeft + spanRight) / 2.0;
        const limit = viewportWidth - DoomLineSideElevationPainter.MARGIN;
        outRef.addOverlayLabel(
            center + half > limit ? limit - half : center,
            spanBottom + self.NAME_GAP + measurerRef.getTextHeight(DoomLineSideElevationPainter.FONT_SIZE) / 2.0,
            name,
            self.WHITE,
            DoomLineSideElevationPainter.FONT_SIZE,
            Gizmo2DDrawList.Alignment.CENTER,
        );
    }

    /// BORROW: `outRef`: valid during the call
    private static addVeil(outRef: Gizmo2DDrawList, left: number, top: number, right: number, bottom: number): void {
        if (right - left <= 0.0 || bottom - top <= 0.0) {
            return;
        }
        outRef.addPolygon(
            [left, right, right, left],
            [top, top, bottom, bottom],
            0.0,
            DoomBspLineSegmentElevationPainter.BLACK,
            DoomBspLineSegmentElevationPainter.VEIL_OPACITY,
        );
    }

    /**
    The name of the line segment, its offset and its length in map units, such as "seg[202]  offset 64, length 128"
    */
    public static getName(elevation: DoomBspLineSegmentElevation): string {
        return (
            "seg[" +
            String(elevation.getLineSegment()) +
            "]  offset " +
            String(elevation.getOffset()) +
            ", length " +
            String(Math.round(elevation.getSpanLength()))
        );
    }
}
