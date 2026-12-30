package vsdk.toolkit.render.feedback;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.gui.feedback.ProgressMonitor;
import vsdk.toolkit.render.gizmo.GizmoPrimitiveSink;

/**
Presentation of a `ProgressMonitor` as a bar, shared by every adapter that
draws it: a frame in `FRAME_COLOR`, its interior (`FRAME_BORDER` inside it)
in `BACKGROUND_COLOR` and, over the interior, the bar in `BAR_COLOR`, as long
as the percent of the monitor.
*/
public final class ProgressMonitorPainter
{
    public static final ColorRgb FRAME_COLOR = new ColorRgb(
        0, (float)0x51/(float)0xFF, (float)0x5B/(float)0xFF);
    public static final ColorRgb BACKGROUND_COLOR = new ColorRgb(
        (float)0xFD/(float)0xFF, (float)0x98/(float)0xFF,
        (float)0xA1/(float)0xFF);
    public static final ColorRgb BAR_COLOR = new ColorRgb(0, 1, 0);
    /// Width of the frame, in the units of the area of the bar
    public static final double FRAME_BORDER = 0.05;

    private ProgressMonitorPainter()
    {
    }

    /**
    Adds the three rectangles of the bar, in that order, over the plane z = 0.
    @param outRef sink receiving the polygons
    @param monitorRef monitor whose percent is presented
    @param x0 left of the area of the bar
    @param y0 bottom of the area of the bar
    @param xSize width of the area of the bar
    @param ySize height of the area of the bar
    */
    /// BORROW: `outRef`, `monitorRef`: valid during the call.
    public static void paint(GizmoPrimitiveSink outRef, ProgressMonitor monitorRef,
                             double x0, double y0, double xSize, double ySize)
    {
        if ( outRef == null || monitorRef == null ) {
            return;
        }
        addRectangle(outRef, x0, y0, xSize, ySize, 0.0, FRAME_COLOR);
        addRectangle(outRef, x0, y0, xSize, ySize, FRAME_BORDER, BACKGROUND_COLOR);
        addRectangle(outRef, x0 + FRAME_BORDER, y0 + FRAME_BORDER,
            (xSize - 2*FRAME_BORDER)*monitorRef.getCurrentPercent()/100.0,
            ySize - 2*FRAME_BORDER, 0.0, BAR_COLOR);
    }

    /// BORROW: `outRef`: valid during the call.
    private static void addRectangle(GizmoPrimitiveSink outRef, double x0,
                                     double y0, double xSize, double ySize,
                                     double border, ColorRgb color)
    {
        outRef.addPolygon(new Vector3Dd[] {
            new Vector3Dd(x0 + border, y0 + border, 0),
            new Vector3Dd(x0 + xSize - border, y0 + border, 0),
            new Vector3Dd(x0 + xSize - border, y0 + ySize - border, 0),
            new Vector3Dd(x0 + border, y0 + ySize - border, 0)
        }, color, 1.0);
    }
}
