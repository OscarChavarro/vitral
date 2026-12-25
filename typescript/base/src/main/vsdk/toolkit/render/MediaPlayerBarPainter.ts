import { ColorRgb } from "../common/color/ColorRgb.js";
import { MediaPlayerBar } from "../gui/media/MediaPlayerBar.js";
import { Gizmo2DDrawList } from "./gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "./gizmo/InputGizmo2DPainter.js";

/**
Port of `vsdk.toolkit.render.MediaPlayerBarPainter`.

The texts of a `MediaPlayerBar`, in a `Gizmo2DDrawList` in pixels from the upper left corner of the surface: at
the right of the view of its scene, over what the surface shows, the title in a first line and the position, the
duration and the state in a second one (`0:00.25 / 0:01.10  playing`), white over a black shadow so that they are
read over any scene. The scene of the bar is drawn by the backend in its view, without a background.
*/
export class MediaPlayerBarPainter {
    public static readonly FONT_SIZE = 16;
    /** The space between the view of the scene and the texts */
    public static readonly PADDING = 12.0;
    /** The distance between the middles of both lines */
    public static readonly LINE_HEIGHT = 22.0;
    /** How far the shadow of a text goes right and down */
    public static readonly SHADOW_OFFSET = 2.0;
    private static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static readonly SHADOW = new ColorRgb(0.0, 0.0, 0.0);

    private constructor() {}

    /** The word of a state of the player */
    public static getStateName(state: number): string {
        switch (state) {
            case MediaPlayerBar.PLAYING:
                return "playing";
            case MediaPlayerBar.PAUSED:
                return "paused";
            default:
                return "stopped";
        }
    }

    /** The second line of the texts: the position, the duration and the state */
    public static getTimeText(bar: MediaPlayerBar): string {
        return (
            MediaPlayerBar.formatTime(bar.getPosition()) +
            " / " +
            MediaPlayerBar.formatTime(bar.getDuration()) +
            "  " +
            MediaPlayerBarPainter.getStateName(bar.getState())
        );
    }

    /**
    Adds the texts at the right of the view of the scene, centered on its height
    @param measurer measures the text as the backend draws it, to start the texts at the same left side
    */
    /// BORROW: `outRef`: valid during the call
    public static paint(
        outRef: Gizmo2DDrawList,
        bar: MediaPlayerBar,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const painter = MediaPlayerBarPainter;
        const left = bar.getPanelX() + bar.getPanelWidth() + painter.PADDING;
        const middle = bar.getPanelY() + bar.getPanelHeight() / 2.0;
        const title = bar.getTitle();
        if (title.length === 0) {
            painter.addText(outRef, measurer, painter.getTimeText(bar), left, middle);
            return;
        }
        painter.addText(outRef, measurer, title, left, middle - painter.LINE_HEIGHT / 2.0);
        painter.addText(outRef, measurer, painter.getTimeText(bar), left, middle + painter.LINE_HEIGHT / 2.0);
    }

    /// BORROW: `outRef`: valid during the call
    private static addText(
        outRef: Gizmo2DDrawList,
        measurer: InputGizmo2DPainter.TextMeasurer,
        text: string,
        left: number,
        middle: number,
    ): void {
        const painter = MediaPlayerBarPainter;
        const x = left + measurer.getTextWidth(text, painter.FONT_SIZE) / 2.0;
        outRef.addOverlayLabel(
            x + painter.SHADOW_OFFSET,
            middle + painter.SHADOW_OFFSET,
            text,
            painter.SHADOW,
            painter.FONT_SIZE,
            Gizmo2DDrawList.Alignment.CENTER,
        );
        outRef.addOverlayLabel(x, middle, text, painter.WHITE, painter.FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
    }
}
