package vsdk.toolkit.render.viewport;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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
    @param out sink receiving the polygons, in the normalized device
    coordinates of the whole surface of the set (z = 0)
    @param viewportSet set the viewport belongs to
    @param viewport the viewport
    */
    public static void paintBorder(GizmoPrimitiveSink out,
                                   ViewportSet viewportSet, Viewport viewport)
    {
        if ( out == null || viewportSet == null || viewport == null ||
             !viewport.isActive() || viewport.getBorder() <= 0 ) {
            return;
        }
        double epsilonx = 2.0 / ((double)viewportSet.getSizeXInPixels());
        double epsilony = 2.0 / ((double)viewportSet.getSizeYInPixels());
        double dx = viewport.getBorder() * epsilonx;
        double dy = viewport.getBorder() * epsilony;
        double x1 = viewport.getStartXPercent()*2 - 1;
        double y1 = viewport.getStartYPercent()*2 - 1;
        double x2 = x1 + viewport.getSizeXPercent()*2;
        double y2 = y1 + viewport.getSizeYPercent()*2;
        ColorRgb outer = viewportSet.isSelected(viewport) ?
            SELECTED_BORDER_COLOR : BORDER_COLOR;

        out.addPolygon(rectangle(x1, y1, x2, y2), outer, 1.0);
        out.addPolygon(rectangle(x1 + 2*dx, y1 + 2*dy, x2 - 2*dx, y2 - 2*dy),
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
    @param camera camera that views the grid
    @return the transformation of the grid: the identity (plane z = 0),
    except for an orthogonal camera that looks at it from a side, for which
    the grid is turned to face it
    */
    public static Matrix4x4d calculateGridTransform(Camera camera)
    {
        Matrix4x4d r = camera.getRotation();
        double yaw = Math.toDegrees(r.obtainEulerYawAngle());
        double pitch = Math.toDegrees(r.obtainEulerPitchAngle());

        if ( camera.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL &&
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
    @param out sink receiving the segments, one pixel wide, in world
    coordinates
    @param camera camera that views the grid (see `calculateGridTransform`)
    */
    public static void paintGrid(GizmoPrimitiveSink out, Camera camera)
    {
        if ( out == null || camera == null ) {
            return;
        }
        Matrix4x4d m = calculateGridTransform(camera);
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
            addGridLine(out, m, minx + ((double)x)*dx, miny,
                minx + ((double)x)*dx, maxy, GRID_COLOR);
        }
        for ( y = 0; y <= ny; y++ ) {
            if ( y == ny/2 ) continue;
            addGridLine(out, m, minx, minx + ((double)y)*dy, maxx,
                minx + ((double)y)*dy, GRID_COLOR);
        }
        addGridLine(out, m, minx + ((double)(nx/2))*dx, miny,
            minx + ((double)(nx/2))*dx, maxy, GRID_AXES_COLOR);
        addGridLine(out, m, minx, minx + ((double)(ny/2))*dy, maxx,
            minx + ((double)(ny/2))*dy, GRID_AXES_COLOR);
    }

    private static void addGridLine(GizmoPrimitiveSink out, Matrix4x4d m,
                                    double x0, double y0, double x1, double y1,
                                    ColorRgb color)
    {
        out.addSegment(m.multiply(new Vector3Dd(x0, y0, 0)),
            m.multiply(new Vector3Dd(x1, y1, 0)), color, 1.0, 0.0);
    }

    /**
    Adds the title of a viewport, as given by the viewport set (it follows
    the active camera and the language selected by the user), in the color
    the set gives it (it depends on whether the viewport is selected) and in
    a size that follows the screen resolution (see `ViewportElementScaler`),
    and informs the viewport of the area of the title.
    @param out list receiving the label, in pixels of the viewport from its
    upper left corner
    @param viewportSet set the viewport belongs to
    @param viewport the viewport
    @param measurer measures the text as the backend draws it
    */
    public static void paintTitle(Gizmo2DDrawList out, ViewportSet viewportSet,
                                  Viewport viewport,
                                  InputGizmo2DPainter.TextMeasurer measurer)
    {
        if ( out == null || viewportSet == null || viewport == null ||
             measurer == null ) {
            return;
        }
        ViewportElementScaler elementScaler = viewportSet.getElementScaler();
        String title = viewportSet.getTitleFor(viewport);
        int fontSize = elementScaler.scaleSize(BASE_TITLE_FONT_SIZE);
        int borderx = elementScaler.scaleSize(BASE_TITLE_BORDER_X);
        int bordery = elementScaler.scaleSize(BASE_TITLE_BORDER_Y);
        int width = measurer.getTextWidth(title, fontSize);
        int height = measurer.getTextHeight(fontSize);

        // The area of the title (its border included, so it can be easily
        // pointed) is informed to the model, for interaction
        viewport.setTitleArea(0, 0, width + 2*borderx, height + 2*bordery);
        out.addOverlayLabel(borderx, height + bordery, title,
            viewportSet.getTitleColorFor(viewport), fontSize,
            Gizmo2DDrawList.Alignment.LOWER_LEFT);
    }
}
