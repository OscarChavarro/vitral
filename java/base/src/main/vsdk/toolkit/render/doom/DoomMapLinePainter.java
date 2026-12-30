package vsdk.toolkit.render.doom;

// Java classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineFrame;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineSideFrame;
import vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
Presents lines of a map of the Doom engine, which are upright frames of its 3D model (DoomMapLineFrame): a yellow line
at each height, and one at each end of the frame, from the lowest height to the highest one. Seen from above a frame is
one yellow line.

Each line of a frame is a quadrilateral that faces the camera, so that it has a thickness, which is the same in pixels
at any distance: WIDTH, or EMPHASIZED_WIDTH for a line drawn alone, which also has the numbers of its two vertices in
yellow beyond its ends.

An oriented edge (DoomMapLineSideFrame) is the frame of its line with a mark at each height: a short line from the middle
of the edge into its sector, perpendicular to it. The sector is at the right of the edge, so the mark tells its direction.
An edge selected in the ring of its sector has SELECTED_SIDE_WIDTH, and the others RING_SIDE_WIDTH.

The backends that draw the lists are the `DoomMapLineRenderer`s of each adapter (`WebGLDoomMapLineRenderer`...).
*/
public final class DoomMapLinePainter
{
    /// The thickness of a line, in pixels
    public static final double WIDTH = 3.0;
    public static final double EMPHASIZED_WIDTH = 6.0;
    /// The thickness of an oriented edge selected in the ring of its sector, and of the other edges of the ring
    public static final double SELECTED_SIDE_WIDTH = 12.0;
    public static final double RING_SIDE_WIDTH = 1.5;
    /// The length of the mark of an oriented edge, in pixels
    public static final double MARK_LENGTH = 12.0;
    public static final double EMPHASIZED_MARK_LENGTH = 24.0;
    /// The longest mark of an edge, as a part of its length, so that the marks of short edges do not cover them
    public static final double MARK_PROPORTION = 0.4;
    public static final int FONT_SIZE = 22;
    /// The distance from an end of the line to the number of its vertex, in pixels
    public static final double LABEL_GAP = 10.0;
    private static final ColorRgb YELLOW = new ColorRgb(1.0, 1.0, 0.0);

    private DoomMapLinePainter()
    {
    }

    /**
    Adds the quadrilaterals of some frames, as one list of triangles.
    @param outRef list that receives the triangles, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    @param emphasized whether the lines are thicker, as a line alone is
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call.
    public static void paintFrames(Gizmo3DDrawList outRef, ArrayList<DoomMapLineFrame> frames, Camera cameraRef,
        boolean emphasized)
    {
        final CameraRaySampler view = new CameraRaySampler(cameraRef);
        final double near = cameraRef.getNearPlaneDistance();
        final double width = emphasized ? EMPHASIZED_WIDTH : WIDTH;
        final ArrayList<Vector3Dd> triangles = new ArrayList<Vector3Dd>();

        for ( int i = 0; i < frames.size(); i++ ) {
            addFrame(triangles, frames.get(i), view, near, width);
        }
        outRef.addTriangles(triangles.toArray(new Vector3Dd[0]), YELLOW, 1.0);
    }

    /**
    Adds the quadrilaterals of some oriented edges, with their marks, as one list of triangles.
    @param outRef list that receives the triangles, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    @param width the thickness of the lines, in pixels: WIDTH, SELECTED_SIDE_WIDTH or RING_SIDE_WIDTH
    @param markLength the length of the marks, in pixels: MARK_LENGTH or EMPHASIZED_MARK_LENGTH
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call.
    public static void paintSides(Gizmo3DDrawList outRef, ArrayList<DoomMapLineSideFrame> sides, Camera cameraRef,
        double width, double markLength)
    {
        final CameraRaySampler view = new CameraRaySampler(cameraRef);
        final double near = cameraRef.getNearPlaneDistance();
        final ArrayList<Vector3Dd> triangles = new ArrayList<Vector3Dd>();

        for ( int i = 0; i < sides.size(); i++ ) {
            addFrame(triangles, sides.get(i).getFrame(), view, near, width);
            addMarks(triangles, sides.get(i).getFrame(), view, near, width, markLength);
        }
        outRef.addTriangles(triangles.toArray(new Vector3Dd[0]), YELLOW, 1.0);
    }

    /// BORROW: `trianglesRef`: valid during the call.
    private static void addFrame(ArrayList<Vector3Dd> trianglesRef, DoomMapLineFrame frame, CameraRaySampler view,
        double near, double width)
    {
        final DoomMapVertexColumn start = frame.getStart();
        final DoomMapVertexColumn end = frame.getEnd();
        for ( int i = 0; i < frame.getHeightCount(); i++ ) {
            addLine(trianglesRef, pointOf(start, start.getHeight(i)), pointOf(end, end.getHeight(i)), view, near, width);
        }
        addLine(trianglesRef, pointOf(start, start.getLowest()), pointOf(start, start.getHighest()), view, near, width);
        addLine(trianglesRef, pointOf(end, end.getLowest()), pointOf(end, end.getHighest()), view, near, width);
    }

    /**
    Adds the mark of each height of an edge, from its middle to its right
    */
    /// BORROW: `trianglesRef`: valid during the call.
    private static void addMarks(ArrayList<Vector3Dd> trianglesRef, DoomMapLineFrame frame, CameraRaySampler view,
        double near, double width, double markLength)
    {
        final boolean orthogonal = view.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL;
        for ( int i = 0; i < frame.getHeightCount(); i++ ) {
            final Vector3Dd start = pointOf(frame.getStart(), frame.getHeight(i));
            final Vector3Dd along = pointOf(frame.getEnd(), frame.getHeight(i)).subtract(start);
            final double edgeLength = along.length();
            if ( edgeLength <= 0.0 ) {
                continue;
            }
            final Vector3Dd middle = start.add(along.multiply(0.5));
            final double depth = middle.subtract(view.getEyePosition()).dotProduct(view.getFront());
            double pixel = view.getViewPlaneHeight() / Math.max(1.0, view.getViewportYSize());
            if ( !orthogonal ) {
                pixel *= Math.max(near, depth);
            }
            final double length = Math.min(markLength * pixel, MARK_PROPORTION * edgeLength);
            final Vector3Dd right = new Vector3Dd(along.y() / edgeLength, -along.x() / edgeLength, 0.0);
            addLine(trianglesRef, middle, middle.add(right.multiply(length)), view, near, width);
        }
    }

    private static Vector3Dd pointOf(DoomMapVertexColumn column, int height)
    {
        return new Vector3Dd(column.getPosition().x(), column.getPosition().y(), height);
    }

    /**
    Adds the two triangles of the quadrilateral of a segment: its ends moved to both sides across the direction of the
    view. Its part behind the near plane of a perspective camera is left out, and a segment seen along its direction has
    no quadrilateral.
    */
    /// BORROW: `trianglesRef`: valid during the call.
    private static void addLine(ArrayList<Vector3Dd> trianglesRef, Vector3Dd start, Vector3Dd end, CameraRaySampler view,
        double near, double width)
    {
        final boolean orthogonal = view.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL;
        double startDepth = start.subtract(view.getEyePosition()).dotProduct(view.getFront());
        double endDepth = end.subtract(view.getEyePosition()).dotProduct(view.getFront());
        Vector3Dd from = start;
        Vector3Dd to = end;

        if ( !orthogonal ) {
            if ( startDepth < near && endDepth < near ) {
                return;
            }
            if ( startDepth < near ) {
                from = start.add(end.subtract(start).multiply((near - startDepth) / (endDepth - startDepth)));
                startDepth = near;
            } else if ( endDepth < near ) {
                to = start.add(end.subtract(start).multiply((near - startDepth) / (endDepth - startDepth)));
                endDepth = near;
            }
        }
        // The normal of the plane of the segment and the eye is across every point of the segment
        final Vector3Dd along = to.subtract(from);
        final Vector3Dd towards = orthogonal ? view.getFront() : from.subtract(view.getEyePosition());
        final Vector3Dd normal = along.crossProduct(towards);
        if ( normal.length() <= 1.0e-9 * along.length() * towards.length() ) {
            return;
        }
        final double halfWidth = width / 2.0 * view.getViewPlaneHeight() / Math.max(1.0, view.getViewportYSize());
        final Vector3Dd across = normal.normalized().multiply(halfWidth);
        final Vector3Dd fromAcross = orthogonal ? across : across.multiply(startDepth);
        final Vector3Dd toAcross = orthogonal ? across : across.multiply(endDepth);

        trianglesRef.add(from.subtract(fromAcross));
        trianglesRef.add(to.subtract(toAcross));
        trianglesRef.add(to.add(toAcross));
        trianglesRef.add(from.subtract(fromAcross));
        trianglesRef.add(to.add(toAcross));
        trianglesRef.add(from.add(fromAcross));
    }

    /**
    Adds the numbers of the two vertices of a frame, each one beyond its end of the highest line of the frame, or nothing
    for an end that is out of the view.
    @param outRef list that receives the labels, in pixels of the viewport from its upper left corner
    @param cameraRef the camera that shows the map, with its vectors updated
    @param measurerRef the measurer of the texts of the adapter
    */
    /// BORROW: `outRef`, `cameraRef`, `measurerRef`: valid during the call.
    public static void paintLabels(Gizmo2DDrawList outRef, DoomMapLineFrame frame, Camera cameraRef,
                                   InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        final DoomMapVertexColumn start = frame.getStart();
        final DoomMapVertexColumn end = frame.getEnd();
        final Vector3Dd startPixel = cameraRef.projectPoint(pointOf(start, start.getHighest()));
        final Vector3Dd endPixel = cameraRef.projectPoint(pointOf(end, end.getHighest()));
        Vector3Dd outwards = new Vector3Dd(0.0, 0.0, 0.0);

        if ( startPixel != null && endPixel != null && endPixel.subtract(startPixel).length() > 0.0 ) {
            outwards = endPixel.subtract(startPixel).normalized();
        }
        if ( startPixel != null ) {
            addLabel(outRef, start.getIndex(), startPixel, outwards.multiply(-1.0), measurerRef);
        }
        if ( endPixel != null ) {
            addLabel(outRef, end.getIndex(), endPixel, outwards, measurerRef);
        }
    }

    /**
    Without a direction the number goes over the end
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call.
    private static void addLabel(Gizmo2DDrawList outRef, int vertex, Vector3Dd pixel, Vector3Dd outwards,
                                 InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        final String text = Integer.toString(vertex);
        final Vector3Dd direction = outwards.length() > 0.0 ? outwards : new Vector3Dd(0.0, -1.0, 0.0);
        final double distance = LABEL_GAP +
            Math.abs(direction.x()) * measurerRef.getTextWidth(text, FONT_SIZE) / 2.0 +
            Math.abs(direction.y()) * measurerRef.getTextHeight(FONT_SIZE) / 2.0;
        outRef.addOverlayLabel(pixel.x() + distance * direction.x(), pixel.y() + distance * direction.y(), text, YELLOW,
            FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
    }
}
