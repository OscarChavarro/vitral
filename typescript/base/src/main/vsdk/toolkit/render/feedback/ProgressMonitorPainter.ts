import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { ProgressMonitor } from "../../gui/feedback/ProgressMonitor.js";
import type { GizmoPrimitiveSink } from "../gizmo/GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.render.feedback.ProgressMonitorPainter`.

Presentation of a `ProgressMonitor` as a bar, shared by every adapter that
draws it: a frame in `FRAME_COLOR`, its interior (`FRAME_BORDER` inside it)
in `BACKGROUND_COLOR` and, over the interior, the bar in `BAR_COLOR`, as long
as the percent of the monitor.
*/
export class ProgressMonitorPainter {
    // Java computes the channels in float
    public static readonly FRAME_COLOR = new ColorRgb(
        0,
        Math.fround(Math.fround(0x51) / Math.fround(0xff)),
        Math.fround(Math.fround(0x5b) / Math.fround(0xff)),
    );
    public static readonly BACKGROUND_COLOR = new ColorRgb(
        Math.fround(Math.fround(0xfd) / Math.fround(0xff)),
        Math.fround(Math.fround(0x98) / Math.fround(0xff)),
        Math.fround(Math.fround(0xa1) / Math.fround(0xff)),
    );
    public static readonly BAR_COLOR = new ColorRgb(0, 1, 0);
    /// Width of the frame, in the units of the area of the bar
    public static readonly FRAME_BORDER = 0.05;

    private constructor() {}

    /**
    Adds the three rectangles of the bar, in that order, over the plane z = 0.
    @param outRef sink receiving the polygons
    @param monitorRef monitor whose percent is presented
    @param x0 left of the area of the bar
    @param y0 bottom of the area of the bar
    @param xSize width of the area of the bar
    @param ySize height of the area of the bar
    */
    /// BORROW: `outRef`, `monitorRef`: valid during the call
    public static paint(
        outRef: GizmoPrimitiveSink | null,
        monitorRef: ProgressMonitor | null,
        x0: number,
        y0: number,
        xSize: number,
        ySize: number,
    ): void {
        if (outRef === null || monitorRef === null) {
            return;
        }
        const border = ProgressMonitorPainter.FRAME_BORDER;

        ProgressMonitorPainter.addRectangle(outRef, x0, y0, xSize, ySize, 0.0, ProgressMonitorPainter.FRAME_COLOR);
        ProgressMonitorPainter.addRectangle(
            outRef,
            x0,
            y0,
            xSize,
            ySize,
            border,
            ProgressMonitorPainter.BACKGROUND_COLOR,
        );
        ProgressMonitorPainter.addRectangle(
            outRef,
            x0 + border,
            y0 + border,
            ((xSize - 2 * border) * monitorRef.getCurrentPercent()) / 100.0,
            ySize - 2 * border,
            0.0,
            ProgressMonitorPainter.BAR_COLOR,
        );
    }

    /// BORROW: `outRef`: valid during the call
    private static addRectangle(
        outRef: GizmoPrimitiveSink,
        x0: number,
        y0: number,
        xSize: number,
        ySize: number,
        border: number,
        color: ColorRgb,
    ): void {
        outRef.addPolygon(
            [
                new Vector3Dd(x0 + border, y0 + border, 0),
                new Vector3Dd(x0 + xSize - border, y0 + border, 0),
                new Vector3Dd(x0 + xSize - border, y0 + ySize - border, 0),
                new Vector3Dd(x0 + border, y0 + ySize - border, 0),
            ],
            color,
            1.0,
        );
    }
}
