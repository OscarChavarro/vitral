package vsdk.toolkit.render.doom;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.scene.doom.DoomBspLineSegmentElevation;
import vsdk.toolkit.environment.scene.doom.DoomLineSideElevation;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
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
public final class DoomBspLineSegmentElevationPainter
{
    public static final double SPAN_WIDTH = 4.0;
    public static final double CUT_WIDTH = 2.0;
    /** The opacity of the veil over the rest of the side */
    public static final double VEIL_OPACITY = 0.65;
    /** The distance from the frame to the name under it, in pixels */
    public static final int NAME_GAP = 8;
    private static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static final ColorRgb CYAN = new ColorRgb(0.0, 1.0, 1.0);
    private static final ColorRgb BLACK = new ColorRgb(0.0, 0.0, 0.0);

    private DoomBspLineSegmentElevationPainter()
    {
    }

    /**
    The place of the span in the viewport: left, top, right and bottom, in pixels from its upper left corner
    */
    public static double[] calculateSpanRectangle(DoomBspLineSegmentElevation elevation, int viewportWidth,
                                                  int viewportHeight)
    {
        final DoomLineSideElevation side = elevation.getSide();
        final double scale = DoomLineSideElevationPainter.getScale(side, viewportWidth, viewportHeight);
        final double left = DoomLineSideElevationPainter.getLeft(side, viewportWidth, scale);
        final double top = DoomLineSideElevationPainter.MARGIN + DoomLineSideElevationPainter.NAME_HEIGHT;
        return new double[] {
            left + elevation.getSpanStart() * scale, top, left + elevation.getSpanEnd() * scale,
            top + side.getHeight() * scale
        };
    }

    /**
    Adds the veil, the cuts, the frame of the span and the name of the line segment
    @param measurerRef measures the text as the backend draws it, to keep it in the viewport
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call.
    public static void paintSpan(Gizmo2DDrawList outRef, DoomBspLineSegmentElevation elevation, int viewportWidth,
                                 int viewportHeight, InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        final DoomLineSideElevation side = elevation.getSide();
        final double scale = DoomLineSideElevationPainter.getScale(side, viewportWidth, viewportHeight);
        final double left = DoomLineSideElevationPainter.getLeft(side, viewportWidth, scale);
        final double right = left + side.getLength() * scale;
        final double[] span = calculateSpanRectangle(elevation, viewportWidth, viewportHeight);

        addVeil(outRef, left, span[1], span[0], span[3]);
        addVeil(outRef, span[2], span[1], right, span[3]);
        for ( int i = 0; i < elevation.getCuts().size(); i++ ) {
            final double x = left + elevation.getCuts().get(i) * scale;
            outRef.addOverlayLine(x, span[1], x, span[3], CYAN, CUT_WIDTH);
        }
        outRef.addOverlayLine(span[0], span[1], span[2], span[1], WHITE, SPAN_WIDTH);
        outRef.addOverlayLine(span[2], span[1], span[2], span[3], WHITE, SPAN_WIDTH);
        outRef.addOverlayLine(span[2], span[3], span[0], span[3], WHITE, SPAN_WIDTH);
        outRef.addOverlayLine(span[0], span[3], span[0], span[1], WHITE, SPAN_WIDTH);

        final String name = getName(elevation);
        final double half = measurerRef.getTextWidth(name, DoomLineSideElevationPainter.FONT_SIZE) / 2.0;
        final double center = (span[0] + span[2]) / 2.0;
        final double limit = viewportWidth - DoomLineSideElevationPainter.MARGIN;
        outRef.addOverlayLabel(center + half > limit ? limit - half : center,
            span[3] + NAME_GAP + measurerRef.getTextHeight(DoomLineSideElevationPainter.FONT_SIZE) / 2.0, name, WHITE,
            DoomLineSideElevationPainter.FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
    }

    /// BORROW: `outRef`: valid during the call.
    private static void addVeil(Gizmo2DDrawList outRef, double left, double top, double right, double bottom)
    {
        if ( right - left <= 0.0 || bottom - top <= 0.0 ) {
            return;
        }
        outRef.addPolygon(new double[] {left, right, right, left}, new double[] {top, top, bottom, bottom}, 0.0, BLACK,
            VEIL_OPACITY);
    }

    /**
    The name of the line segment, its offset and its length in map units, such as "seg[202]  offset 64, length 128"
    */
    public static String getName(DoomBspLineSegmentElevation elevation)
    {
        return "seg[" + elevation.getLineSegment() + "]  offset " + elevation.getOffset() + ", length " +
            Math.round(elevation.getSpanLength());
    }
}
