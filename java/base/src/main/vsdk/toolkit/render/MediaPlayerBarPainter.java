package vsdk.toolkit.render;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.gui.media.MediaPlayerBar;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
The texts of a `MediaPlayerBar`, in a `Gizmo2DDrawList` in pixels from the upper left corner of the surface: at
the right of the view of its scene, over what the surface shows, the title in a first line and the position, the
duration and the state in a second one (`0:00.25 / 0:01.10  playing`), white over a black shadow so that they are
read over any scene. The scene of the bar is drawn by the backend in its view, without a background.
*/
public final class MediaPlayerBarPainter
{
    public static final int FONT_SIZE = 16;
    /// The space between the view of the scene and the texts
    public static final double PADDING = 12.0;
    /// The distance between the middles of both lines
    public static final double LINE_HEIGHT = 22.0;
    /// How far the shadow of a text goes right and down
    public static final double SHADOW_OFFSET = 2.0;
    private static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static final ColorRgb SHADOW = new ColorRgb(0.0, 0.0, 0.0);

    private MediaPlayerBarPainter()
    {
    }

    /**
    The word of a state of the player
    */
    public static String getStateName(int state)
    {
        switch ( state ) {
            case MediaPlayerBar.PLAYING:
                return "playing";
            case MediaPlayerBar.PAUSED:
                return "paused";
            default:
                return "stopped";
        }
    }

    /**
    The second line of the texts: the position, the duration and the state
    */
    public static String getTimeText(MediaPlayerBar bar)
    {
        return MediaPlayerBar.formatTime(bar.getPosition()) + " / " + MediaPlayerBar.formatTime(bar.getDuration()) +
            "  " + getStateName(bar.getState());
    }

    /**
    Adds the texts at the right of the view of the scene, centered on its height
    @param measurer measures the text as the backend draws it, to start the texts at the same left side
    */
    /// BORROW: `outRef`: valid during the call.
    public static void paint(Gizmo2DDrawList outRef, MediaPlayerBar bar, InputGizmo2DPainter.TextMeasurer measurer)
    {
        final double left = bar.getPanelX() + bar.getPanelWidth() + PADDING;
        final double middle = bar.getPanelY() + bar.getPanelHeight() / 2.0;
        final String title = bar.getTitle();
        if ( title.isEmpty() ) {
            addText(outRef, measurer, getTimeText(bar), left, middle);
            return;
        }
        addText(outRef, measurer, title, left, middle - LINE_HEIGHT / 2.0);
        addText(outRef, measurer, getTimeText(bar), left, middle + LINE_HEIGHT / 2.0);
    }

    /// BORROW: `outRef`: valid during the call.
    private static void addText(Gizmo2DDrawList outRef, InputGizmo2DPainter.TextMeasurer measurer, String text,
                                double left, double middle)
    {
        final double x = left + measurer.getTextWidth(text, FONT_SIZE) / 2.0;
        outRef.addOverlayLabel(x + SHADOW_OFFSET, middle + SHADOW_OFFSET, text, SHADOW, FONT_SIZE,
            Gizmo2DDrawList.Alignment.CENTER);
        outRef.addOverlayLabel(x, middle, text, WHITE, FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
    }
}
