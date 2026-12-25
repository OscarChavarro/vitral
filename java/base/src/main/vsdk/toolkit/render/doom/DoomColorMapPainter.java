package vsdk.toolkit.render.doom;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.doom.DoomColorMap;
import vsdk.toolkit.render.RGBColorPalettePainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;

/**
Presents a `DoomColorMap` as 2D overlay primitives (see `Gizmo2DDrawList`),
for a HUD over a viewport: the bar of a palette A (`RGBColorPalettePainter`)
and, at its right, the bar of the palette B that the map gives
(`DoomColorMap.remap`), with "A", a hollow arrow and "B" over them. Band i of
B is the color of A at the index that the map gives to i: the color that the
Doom engine draws for a texel i under the light of the map. Both bars take
the height of the bar of a palette, and B stands where that bar stands.

The backends that draw the list are the `DoomColorMapRenderer`s of each
adapter (`Jogl4DoomColorMapRenderer`...).
*/
public final class DoomColorMapPainter
{
    public static final int BAR_GAP = 48;
    public static final int FONT_SIZE = RGBColorPalettePainter.FONT_SIZE;
    public static final double ARROW_LENGTH = 28.0;
    public static final double ARROW_HEAD_LENGTH = 10.0;
    public static final double ARROW_HEAD_HALF_HEIGHT = 7.0;
    public static final double ARROW_SHAFT_HALF_HEIGHT = 3.0;
    public static final double ARROW_LINE_WIDTH = 2.0;
    private static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);

    private DoomColorMapPainter()
    {
    }

    /**
    Adds the bars of a palette and of the palette that a map gives it.
    @param outRef list that receives the primitives, in pixels of the viewport
    from its upper left corner
    @param originalRef the palette A (one of PLAYPAL)
    @param map the light map applied to it
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    /// BORROW: `outRef`, `originalRef`: valid during the call.
    public static void paint(Gizmo2DDrawList outRef, RGBColorPalette originalRef,
                             DoomColorMap map, int viewportWidth,
                             int viewportHeight)
    {
        if ( originalRef.size() <= 0 ) {
            return;
        }
        final double barHeight = RGBColorPalettePainter.getBarHeight(viewportHeight);
        final int barWidth = RGBColorPalettePainter.getBarWidth(viewportHeight);
        final double top = (viewportHeight - barHeight) / 2.0;
        final int rightLeft = viewportWidth - RGBColorPalettePainter.RIGHT_MARGIN - barWidth;
        final int leftLeft = rightLeft - BAR_GAP - barWidth;

        RGBColorPalettePainter.paintBar(outRef, originalRef, leftLeft, top, barWidth, barHeight);
        RGBColorPalettePainter.paintBar(outRef, map.remap(originalRef), rightLeft, top, barWidth, barHeight);
        final double y = top / 2.0;
        final double leftCenter = leftLeft + barWidth / 2.0;
        final double rightCenter = rightLeft + barWidth / 2.0;
        outRef.addOverlayLabel(leftCenter, y, "A", WHITE, FONT_SIZE,
            Gizmo2DDrawList.Alignment.CENTER);
        outRef.addOverlayLabel(rightCenter, y, "B", WHITE, FONT_SIZE,
            Gizmo2DDrawList.Alignment.CENTER);
        addArrow(outRef, (leftCenter + rightCenter) / 2.0, y);
    }

    /** The outline of a hollow arrow that points to the right, centered at (x, y). */
    /// BORROW: `outRef`: valid during the call.
    private static void addArrow(Gizmo2DDrawList outRef, double x, double y)
    {
        final double tail = x - ARROW_LENGTH / 2.0;
        final double tip = x + ARROW_LENGTH / 2.0;
        final double neck = tip - ARROW_HEAD_LENGTH;
        final double[] xs = {tail, neck, neck, tip, neck, neck, tail};
        final double[] ys = {
            y - ARROW_SHAFT_HALF_HEIGHT, y - ARROW_SHAFT_HALF_HEIGHT,
            y - ARROW_HEAD_HALF_HEIGHT, y, y + ARROW_HEAD_HALF_HEIGHT,
            y + ARROW_SHAFT_HALF_HEIGHT, y + ARROW_SHAFT_HALF_HEIGHT
        };
        for ( int i = 0; i < xs.length; i++ ) {
            final int next = (i + 1) % xs.length;
            outRef.addOverlayLine(xs[i], ys[i], xs[next], ys[next], WHITE,
                ARROW_LINE_WIDTH);
        }
    }
}
