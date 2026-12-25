package vsdk.toolkit.render;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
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
adapter (`Jogl4RGBColorPaletteRenderer`...), as `AwtRGBColorPaletteRenderer`
is the AWT presentation of a palette.
*/
public final class RGBColorPalettePainter
{
    public static final double HEIGHT_FRACTION = 0.8;
    public static final int MINIMUM_BAR_WIDTH = 24;
    public static final double BAR_WIDTH_FRACTION = 0.04;
    public static final int RIGHT_MARGIN = 48;
    public static final int BORDER_GAP = 2;
    public static final double BORDER_WIDTH = 2.0;
    public static final int TRIANGLE_SIZE = 12;
    public static final int TRIANGLE_GAP = 4;
    public static final int FONT_SIZE = 20;
    public static final int CODE_GAP = 6;
    private static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static final ColorRgb BLACK = new ColorRgb(0.0, 0.0, 0.0);

    private RGBColorPalettePainter()
    {
    }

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
    /// BORROW: `outRef`, `paletteRef`: valid during the call.
    public static void paint(Gizmo2DDrawList outRef, RGBColorPalette paletteRef,
                             String name, int selectedColor,
                             int viewportWidth, int viewportHeight,
                             InputGizmo2DPainter.TextMeasurer measurer)
    {
        final int count = paletteRef.size();
        if ( count <= 0 ) {
            return;
        }
        final double barHeight = getBarHeight(viewportHeight);
        final int barWidth = getBarWidth(viewportHeight);
        final double top = (viewportHeight - barHeight) / 2.0;
        final int left = viewportWidth - RIGHT_MARGIN - barWidth;
        final double band = barHeight / count;

        paintBar(outRef, paletteRef, left, top, barWidth, barHeight);
        final boolean selected = selectedColor >= 0 && selectedColor < count;
        final double y = top + (selectedColor + 0.5) * band;
        if ( selected ) {
            addPointers(outRef, left, barWidth, y);
        }
        outRef.addOverlayLabel(left + barWidth / 2.0, top / 2.0, name, WHITE,
            FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
        if ( selected ) {
            /// OWN: used only in this method; released at its end.
            ColorRgb color = paletteRef.getColorAt(selectedColor);
            String code = colorCode(color != null ? color : BLACK);
            double right = left - BORDER_GAP - TRIANGLE_GAP - TRIANGLE_SIZE - CODE_GAP;
            outRef.addOverlayLabel(right - measurer.getTextWidth(code, FONT_SIZE) / 2.0,
                y, code, WHITE, FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
        }
    }

    /**
    @return the code of a color, `#RRGGBB`, with two uppercase hexadecimal
    digits for each component (from 0 to 1 in the color, 00 to FF in the code)
    */
    public static String colorCode(ColorRgb color)
    {
        return "#" + hexByte(color.getR()) + hexByte(color.getG()) +
            hexByte(color.getB());
    }

    private static String hexByte(double component)
    {
        final long value = Math.max(0, Math.min(255, Math.round(component * 255.0)));
        final String digits = "0123456789ABCDEF";
        return "" + digits.charAt((int)(value / 16)) + digits.charAt((int)(value % 16));
    }

    /** @return the height of the bar of a palette in a viewport */
    public static double getBarHeight(int viewportHeight)
    {
        return viewportHeight * HEIGHT_FRACTION;
    }

    /** @return the width of the bar of a palette in a viewport */
    public static int getBarWidth(int viewportHeight)
    {
        return Math.max(MINIMUM_BAR_WIDTH,
            (int)Math.round(viewportHeight * BAR_WIDTH_FRACTION));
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
    /// BORROW: `outRef`, `paletteRef`: valid during the call.
    public static void paintBar(Gizmo2DDrawList outRef, RGBColorPalette paletteRef,
                                int left, double top, int barWidth,
                                double barHeight)
    {
        final int count = paletteRef.size();
        if ( count <= 0 ) {
            return;
        }
        final double band = barHeight / count;
        for ( int i = 0; i < count; i++ ) {
            final long y0 = Math.round(top + i * band);
            final long y1 = Math.round(top + (i + 1) * band);
            /// OWN: used only in this method; released at its end.
            ColorRgb color = paletteRef.getColorAt(i);
            outRef.addOverlayRectangle(left, y0, barWidth, Math.max(1, y1 - y0),
                color != null ? color : BLACK);
        }
        addFrame(outRef, left - BORDER_GAP, top - BORDER_GAP,
            barWidth + 2 * BORDER_GAP, barHeight + 2 * BORDER_GAP);
    }

    /** The white rectangle around the bar. */
    /// BORROW: `outRef`: valid during the call.
    private static void addFrame(Gizmo2DDrawList outRef, double x, double y,
                                 double width, double height)
    {
        final double right = x + width;
        final double bottom = y + height;
        outRef.addOverlayLine(x, y, right, y, WHITE, BORDER_WIDTH);
        outRef.addOverlayLine(right, y, right, bottom, WHITE, BORDER_WIDTH);
        outRef.addOverlayLine(right, bottom, x, bottom, WHITE, BORDER_WIDTH);
        outRef.addOverlayLine(x, bottom, x, y, WHITE, BORDER_WIDTH);
    }

    /** The two triangles at the sides of the bar, pointing to the height y. */
    /// BORROW: `outRef`: valid during the call.
    private static void addPointers(Gizmo2DDrawList outRef, int left,
                                    int barWidth, double y)
    {
        final double half = TRIANGLE_SIZE / 2.0;
        final double before = left - BORDER_GAP - TRIANGLE_GAP;
        final double after = left + barWidth + BORDER_GAP + TRIANGLE_GAP;
        outRef.addPolygon(new double[] {before - TRIANGLE_SIZE, before, before - TRIANGLE_SIZE},
            new double[] {y - half, y, y + half}, 0.0, WHITE, 1.0);
        outRef.addPolygon(new double[] {after + TRIANGLE_SIZE, after, after + TRIANGLE_SIZE},
            new double[] {y - half, y, y + half}, 0.0, WHITE, 1.0);
    }
}
