package vsdk.toolkit.render.viewport;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.viewport.Viewport;
import vsdk.toolkit.gui.viewport.ViewportElementScaler;
import vsdk.toolkit.gui.viewport.ViewportSet;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.GizmoPrimitiveSink;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
Presentation of the decorations of the viewports of a `ViewportSet`, shared
by every adapter that draws them:

- The border of a viewport (`paintBorder`): a frame, highlighted when the
  viewport is the selected one, around a black area, in the normalized
  device coordinates of the whole surface of the set.
- The reference grid (`paintGrid`): lines over the plane z = 0 (turned to
  face the camera in the orthogonal side views), in world coordinates.
- The title (`paintTitle`): a label at the upper left corner of the
  viewport, whose area (its border included, so it can be easily pointed)
  is informed to the viewport, for interaction.

The adapters draw the primitives with their 3D and 2D draw list renderers.
*/
public final class ViewportDecorationPainter
{
    // Sizes, in pixels, designed for legacy resolutions; they are enlarged
    // for bigger screens by the element scaler of the viewport set
    public static final int BASE_TITLE_FONT_SIZE = 14;
    public static final int BASE_TITLE_BORDER_X = 4;
    public static final int BASE_TITLE_BORDER_Y = 1;

    /// Number of cells of the grid along each axis (an even number)
    public static final int GRID_CELLS = 14;
    /// Side of a cell of the grid
    public static final double GRID_CELL_SIZE = 1.0;
    public static final ColorRgb GRID_COLOR = new ColorRgb(0.37, 0.37, 0.37);
    public static final ColorRgb GRID_AXES_COLOR = new ColorRgb(0, 0, 0);

    public static final ColorRgb SELECTED_BORDER_COLOR = new ColorRgb(1.0, 0.96, 0.0);
    public static final ColorRgb BORDER_COLOR = new ColorRgb(0.21, 0.25, 0.29);
    public static final ColorRgb BORDER_INTERIOR_COLOR = new ColorRgb(0, 0, 0);

    private ViewportDecorationPainter()
    {
    }

    /**
    Adds the border of a viewport: a rectangle covering its area, in the
    color of the border (highlighted if the viewport is the selected one),
    and a black rectangle inside it, two border widths away from its edges.
    Nothing is added for an inactive viewport, or one without border.
    @param outRef sink receiving the polygons, in the normalized device
    coordinates of the whole surface of the set (z = 0)
    @param viewportSetRef set the viewport belongs to
    @param viewportRef the viewport
    */
    /// BORROW: `outRef`, `viewportSetRef`, `viewportRef`: valid during the call.
    public static void paintBorder(GizmoPrimitiveSink outRef,
                                   ViewportSet viewportSetRef, Viewport viewportRef)
    {
        if ( outRef == null || viewportSetRef == null || viewportRef == null ||
             !viewportRef.isActive() || viewportRef.getBorder() <= 0 ) {
            return;
        }
        double epsilonx = 2.0 / ((double)viewportSetRef.getSizeXInPixels());
        double epsilony = 2.0 / ((double)viewportSetRef.getSizeYInPixels());
        double dx = viewportRef.getBorder() * epsilonx;
        double dy = viewportRef.getBorder() * epsilony;
        double x1 = viewportRef.getStartXPercent()*2 - 1;
        double y1 = viewportRef.getStartYPercent()*2 - 1;
        double x2 = x1 + viewportRef.getSizeXPercent()*2;
        double y2 = y1 + viewportRef.getSizeYPercent()*2;
        ColorRgb outer = viewportSetRef.isSelected(viewportRef) ?
            SELECTED_BORDER_COLOR : BORDER_COLOR;

        outRef.addPolygon(rectangle(x1, y1, x2, y2), outer, 1.0);
        outRef.addPolygon(rectangle(x1 + 2*dx, y1 + 2*dy, x2 - 2*dx, y2 - 2*dy),
            BORDER_INTERIOR_COLOR, 1.0);
    }

    private static Vector3Dd[] rectangle(double x1, double y1, double x2,
                                         double y2)
    {
        return new Vector3Dd[] {
            new Vector3Dd(x1, y1, 0),
            new Vector3Dd(x2, y1, 0),
            new Vector3Dd(x2, y2, 0),
            new Vector3Dd(x1, y2, 0)
        };
    }

    /**
    @param cameraRef camera that views the grid
    @return the transformation of the grid: the identity (plane z = 0),
    except for an orthogonal camera that looks at it from a side, for which
    the grid is turned to face it
    */
    /// BORROW: `cameraRef`: valid during the call.
    public static Matrix4x4d calculateGridTransform(Camera cameraRef)
    {
        Matrix4x4d r = cameraRef.getRotation();
        double yaw = Math.toDegrees(r.obtainEulerYawAngle());
        double pitch = Math.toDegrees(r.obtainEulerPitchAngle());

        if ( cameraRef.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL &&
             (pitch > -45 && pitch < 45) ) {
            if ( (yaw > 45 && yaw < 135) || (yaw < -45 && yaw > -135) ) {
                return new Matrix4x4d().axisRotation(Math.toRadians(90), 1, 0, 0);
            }
            return new Matrix4x4d().axisRotation(Math.toRadians(90), 0, 1, 0);
        }
        return new Matrix4x4d();
    }

    /**
    Adds the reference grid: `GRID_CELLS` x `GRID_CELLS` cells of
    `GRID_CELL_SIZE` centered at the origin, in `GRID_COLOR`, with the two
    lines through the origin in `GRID_AXES_COLOR`, drawn last.
    @param outRef sink receiving the segments, one pixel wide, in world
    coordinates
    @param cameraRef camera that views the grid (see `calculateGridTransform`)
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call.
    public static void paintGrid(GizmoPrimitiveSink outRef, Camera cameraRef)
    {
        if ( outRef == null || cameraRef == null ) {
            return;
        }
        Matrix4x4d m = calculateGridTransform(cameraRef);
        int nx = GRID_CELLS;
        int ny = GRID_CELLS;
        double dx = GRID_CELL_SIZE;
        double dy = GRID_CELL_SIZE;
        double minx = -(((double)nx)/2) * dx;
        double maxx = (((double)nx)/2) * dx;
        double miny = -(((double)ny)/2) * dy;
        double maxy = (((double)ny)/2) * dy;
        int x;
        int y;

        for ( x = 0; x <= nx; x++ ) {
            if ( x == nx/2 ) continue;
            addGridLine(outRef, m, minx + ((double)x)*dx, miny,
                minx + ((double)x)*dx, maxy, GRID_COLOR);
        }
        for ( y = 0; y <= ny; y++ ) {
            if ( y == ny/2 ) continue;
            addGridLine(outRef, m, minx, minx + ((double)y)*dy, maxx,
                minx + ((double)y)*dy, GRID_COLOR);
        }
        addGridLine(outRef, m, minx + ((double)(nx/2))*dx, miny,
            minx + ((double)(nx/2))*dx, maxy, GRID_AXES_COLOR);
        addGridLine(outRef, m, minx, minx + ((double)(ny/2))*dy, maxx,
            minx + ((double)(ny/2))*dy, GRID_AXES_COLOR);
    }

    /// BORROW: `outRef`: valid during the call.
    private static void addGridLine(GizmoPrimitiveSink outRef, Matrix4x4d m,
                                    double x0, double y0, double x1, double y1,
                                    ColorRgb color)
    {
        outRef.addSegment(m.multiply(new Vector3Dd(x0, y0, 0)),
            m.multiply(new Vector3Dd(x1, y1, 0)), color, 1.0, 0.0);
    }

    /**
    Adds the title of a viewport, as given by the viewport set (it follows
    the active camera and the language selected by the user), in the color
    the set gives it (it depends on whether the viewport is selected) and in
    a size that follows the screen resolution (see `ViewportElementScaler`),
    and informs the viewport of the area of the title.
    @param outRef list receiving the label, in pixels of the viewport from its
    upper left corner
    @param viewportSetRef set the viewport belongs to
    @param viewportRef the viewport
    @param measurerRef measures the text as the backend draws it
    */
    /// BORROW: `outRef`, `viewportSetRef`, `viewportRef`, `measurerRef`: valid during the call.
    public static void paintTitle(Gizmo2DDrawList outRef, ViewportSet viewportSetRef,
                                  Viewport viewportRef,
                                  InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        if ( outRef == null || viewportSetRef == null || viewportRef == null ||
             measurerRef == null ) {
            return;
        }
        /// BORROW: result of `ViewportSet.getElementScaler`; valid in this method.
        ViewportElementScaler elementScalerRef = viewportSetRef.getElementScaler();
        String title = viewportSetRef.getTitleFor(viewportRef);
        int fontSize = elementScalerRef.scaleSize(BASE_TITLE_FONT_SIZE);
        int borderx = elementScalerRef.scaleSize(BASE_TITLE_BORDER_X);
        int bordery = elementScalerRef.scaleSize(BASE_TITLE_BORDER_Y);
        int width = measurerRef.getTextWidth(title, fontSize);
        int height = measurerRef.getTextHeight(fontSize);

        // The area of the title (its border included, so it can be easily
        // pointed) is informed to the model, for interaction
        viewportRef.setTitleArea(0, 0, width + 2*borderx, height + 2*bordery);
        outRef.addOverlayLabel(borderx, height + bordery, title,
            viewportSetRef.getTitleColorFor(viewportRef), fontSize,
            Gizmo2DDrawList.Alignment.LOWER_LEFT);
    }
}
