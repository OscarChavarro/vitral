package vsdk.toolkit.render.doom;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
Presents a vertex of a map of the Doom engine, which is a column of vertices of its 3D model (DoomMapVertexColumn): a
red point at each height, the edges of a white box around them, from the lowest one to the highest one, and the index
of the vertex in white beside the highest one, over the scene. Seen from above it is a white square with a red point
at its center and its index.

The box is getBoxSize wide: BOX_SIZE map units, or more in an orthogonal view that shows the map so small that the
square would be lost. A vertex drawn alone is emphasized: its points, lines and text are larger.

The backends that draw the lists are the `DoomMapVertexRenderer`s of each adapter (`WebGLDoomMapVertexRenderer`...).
*/
public final class DoomMapVertexPainter
{
    /// The width of a box, in map units
    public static final double BOX_SIZE = 8.0;
    /// The least width of a box in an orthogonal view, in pixels
    public static final double MINIMUM_BOX_PIXELS = 10.0;
    public static final double POINT_SIZE = 4.0;
    public static final double EMPHASIZED_POINT_SIZE = 9.0;
    public static final double LINE_WIDTH = 1.0;
    public static final double EMPHASIZED_LINE_WIDTH = 2.0;
    public static final int FONT_SIZE = 11;
    public static final int EMPHASIZED_FONT_SIZE = 22;
    /// The distance from the box to its index, in pixels
    public static final double LABEL_GAP = 3.0;
    public static final int NOTE_FONT_SIZE = 16;
    /// The distance from a vertex to its note, in pixels
    public static final double NOTE_GAP = 8.0;
    private static final double POINT_DEPTH_BIAS = -2.0e-4;
    private static final double LINE_DEPTH_BIAS = -1.0e-4;
    private static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static final ColorRgb RED = new ColorRgb(1.0, 0.0, 0.0);

    private DoomMapVertexPainter()
    {
    }

    /**
    The width of the boxes for a camera, in map units
    */
    public static double getBoxSize(Camera camera)
    {
        if ( camera.getProjectionMode() != Camera.PROJECTION_MODE_ORTHOGONAL ) {
            return BOX_SIZE;
        }
        final double unitsPerPixel = 2.0 / (camera.getOrthogonalZoom() * Math.max(1.0, camera.getViewportYSize()));
        return Math.max(BOX_SIZE, MINIMUM_BOX_PIXELS * unitsPerPixel);
    }

    /**
    Adds the box of a column.
    @param outRef list that receives the edges, in map units
    @param boxSize the width of the box, in map units
    */
    /// BORROW: `outRef`: valid during the call.
    public static void paintBox(Gizmo3DDrawList outRef, DoomMapVertexColumn column, double boxSize, boolean emphasized)
    {
        final double half = boxSize / 2.0;
        final double x = column.getPosition().x();
        final double y = column.getPosition().y();
        final double width = emphasized ? EMPHASIZED_LINE_WIDTH : LINE_WIDTH;
        final double[] cornerX = { x - half, x + half, x + half, x - half };
        final double[] cornerY = { y - half, y - half, y + half, y + half };

        for ( int i = 0; i < 4; i++ ) {
            final int next = (i + 1) % 4;
            final Vector3Dd low = new Vector3Dd(cornerX[i], cornerY[i], column.getLowest());
            final Vector3Dd high = new Vector3Dd(cornerX[i], cornerY[i], column.getHighest());
            outRef.addSegment(low, new Vector3Dd(cornerX[next], cornerY[next], column.getLowest()), WHITE, width,
                LINE_DEPTH_BIAS);
            outRef.addSegment(high, new Vector3Dd(cornerX[next], cornerY[next], column.getHighest()), WHITE, width,
                LINE_DEPTH_BIAS);
            outRef.addSegment(low, high, WHITE, width, LINE_DEPTH_BIAS);
        }
    }

    /**
    Adds the points of a column, one for each of its 3D vertices.
    @param outRef list that receives the points, in map units
    */
    /// BORROW: `outRef`: valid during the call.
    public static void paintPoints(Gizmo3DDrawList outRef, DoomMapVertexColumn column, boolean emphasized)
    {
        for ( int i = 0; i < column.getHeightCount(); i++ ) {
            outRef.addPoint(
                new Vector3Dd(column.getPosition().x(), column.getPosition().y(), column.getHeight(i)), RED,
                emphasized ? EMPHASIZED_POINT_SIZE : POINT_SIZE, POINT_DEPTH_BIAS);
        }
    }

    /**
    Adds the index of a column beside its highest vertex, or nothing when that vertex is out of the view.
    @param outRef list that receives the label, in pixels of the viewport from its upper left corner
    @param cameraRef the camera that shows the map, with its vectors updated
    @param boxSize the width of the box, in map units
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call.
    public static void paintLabel(Gizmo2DDrawList outRef, DoomMapVertexColumn column, Camera cameraRef, double boxSize,
        boolean emphasized)
    {
        final Vector3Dd top =
            new Vector3Dd(column.getPosition().x(), column.getPosition().y(), column.getHighest());
        final Vector3Dd pixel = cameraRef.projectPoint(top);
        if ( pixel == null ) {
            return;
        }
        double gap = LABEL_GAP;
        if ( cameraRef.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL ) {
            gap += boxSize / 2.0 * cameraRef.getOrthogonalZoom() * cameraRef.getViewportYSize() / 2.0;
        }
        outRef.addOverlayLabel(pixel.x() + gap, pixel.y(), Integer.toString(column.getIndex()), WHITE,
            emphasized ? EMPHASIZED_FONT_SIZE : FONT_SIZE, Gizmo2DDrawList.Alignment.LOWER_LEFT);
    }

    /**
    Adds a note about a vertex of the 3D model, centered over it (under it near the top of the view) and moved to be
    whole inside the view, or nothing when the vertex is out of the view.
    @param outRef list that receives the note, in pixels of the viewport from its upper left corner
    @param position where the vertex is, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    @param measurerRef the measurer of the texts of the adapter
    */
    /// BORROW: `outRef`, `cameraRef`, `measurerRef`: valid during the call.
    public static void paintNote(Gizmo2DDrawList outRef, Vector3Dd position, String text, Camera cameraRef,
                                 InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        final Vector3Dd pixel = cameraRef.projectPoint(position);
        if ( pixel == null ) {
            return;
        }
        final double half = measurerRef.getTextWidth(text, NOTE_FONT_SIZE) / 2.0 + NOTE_GAP;
        final double x = Math.max(half, Math.min(cameraRef.getViewportXSize() - half, pixel.x()));
        final double distance = NOTE_GAP + measurerRef.getTextHeight(NOTE_FONT_SIZE) / 2.0;
        final double y = pixel.y() < 2.0 * distance ? pixel.y() + distance : pixel.y() - distance;
        outRef.addOverlayLabel(x, y, text, WHITE, NOTE_FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
    }
}
