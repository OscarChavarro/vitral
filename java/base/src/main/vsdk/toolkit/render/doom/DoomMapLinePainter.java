package vsdk.toolkit.render.doom;

// Java classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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
    @param out list that receives the triangles, in map units
    @param camera the camera that shows the map, with its vectors updated
    @param emphasized whether the lines are thicker, as a line alone is
    */
    public static void paintFrames(Gizmo3DDrawList out, ArrayList<DoomMapLineFrame> frames, Camera camera,
        boolean emphasized)
    {
        final CameraRaySampler view = new CameraRaySampler(camera);
        final double near = camera.getNearPlaneDistance();
        final double width = emphasized ? EMPHASIZED_WIDTH : WIDTH;
        final ArrayList<Vector3Dd> triangles = new ArrayList<Vector3Dd>();

        for ( int i = 0; i < frames.size(); i++ ) {
            addFrame(triangles, frames.get(i), view, near, width);
        }
        out.addTriangles(triangles.toArray(new Vector3Dd[0]), YELLOW, 1.0);
    }

    /**
    Adds the quadrilaterals of some oriented edges, with their marks, as one list of triangles.
    @param out list that receives the triangles, in map units
    @param camera the camera that shows the map, with its vectors updated
    @param width the thickness of the lines, in pixels: WIDTH, SELECTED_SIDE_WIDTH or RING_SIDE_WIDTH
    @param markLength the length of the marks, in pixels: MARK_LENGTH or EMPHASIZED_MARK_LENGTH
    */
    public static void paintSides(Gizmo3DDrawList out, ArrayList<DoomMapLineSideFrame> sides, Camera camera,
        double width, double markLength)
    {
        final CameraRaySampler view = new CameraRaySampler(camera);
        final double near = camera.getNearPlaneDistance();
        final ArrayList<Vector3Dd> triangles = new ArrayList<Vector3Dd>();

        for ( int i = 0; i < sides.size(); i++ ) {
            addFrame(triangles, sides.get(i).getFrame(), view, near, width);
            addMarks(triangles, sides.get(i).getFrame(), view, near, width, markLength);
        }
        out.addTriangles(triangles.toArray(new Vector3Dd[0]), YELLOW, 1.0);
    }

    private static void addFrame(ArrayList<Vector3Dd> triangles, DoomMapLineFrame frame, CameraRaySampler view,
        double near, double width)
    {
        final DoomMapVertexColumn start = frame.getStart();
        final DoomMapVertexColumn end = frame.getEnd();
        for ( int i = 0; i < frame.getHeightCount(); i++ ) {
            addLine(triangles, pointOf(start, start.getHeight(i)), pointOf(end, end.getHeight(i)), view, near, width);
        }
        addLine(triangles, pointOf(start, start.getLowest()), pointOf(start, start.getHighest()), view, near, width);
        addLine(triangles, pointOf(end, end.getLowest()), pointOf(end, end.getHighest()), view, near, width);
    }

    /**
    Adds the mark of each height of an edge, from its middle to its right
    */
    private static void addMarks(ArrayList<Vector3Dd> triangles, DoomMapLineFrame frame, CameraRaySampler view,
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
            addLine(triangles, middle, middle.add(right.multiply(length)), view, near, width);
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
    private static void addLine(ArrayList<Vector3Dd> triangles, Vector3Dd start, Vector3Dd end, CameraRaySampler view,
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

        triangles.add(from.subtract(fromAcross));
        triangles.add(to.subtract(toAcross));
        triangles.add(to.add(toAcross));
        triangles.add(from.subtract(fromAcross));
        triangles.add(to.add(toAcross));
        triangles.add(from.add(fromAcross));
    }

    /**
    Adds the numbers of the two vertices of a frame, each one beyond its end of the highest line of the frame, or nothing
    for an end that is out of the view.
    @param out list that receives the labels, in pixels of the viewport from its upper left corner
    @param camera the camera that shows the map, with its vectors updated
    @param measurer the measurer of the texts of the adapter
    */
    public static void paintLabels(Gizmo2DDrawList out, DoomMapLineFrame frame, Camera camera,
                                   InputGizmo2DPainter.TextMeasurer measurer)
    {
        final DoomMapVertexColumn start = frame.getStart();
        final DoomMapVertexColumn end = frame.getEnd();
        final Vector3Dd startPixel = camera.projectPoint(pointOf(start, start.getHighest()));
        final Vector3Dd endPixel = camera.projectPoint(pointOf(end, end.getHighest()));
        Vector3Dd outwards = new Vector3Dd(0.0, 0.0, 0.0);

        if ( startPixel != null && endPixel != null && endPixel.subtract(startPixel).length() > 0.0 ) {
            outwards = endPixel.subtract(startPixel).normalized();
        }
        if ( startPixel != null ) {
            addLabel(out, start.getIndex(), startPixel, outwards.multiply(-1.0), measurer);
        }
        if ( endPixel != null ) {
            addLabel(out, end.getIndex(), endPixel, outwards, measurer);
        }
    }

    /**
    Without a direction the number goes over the end
    */
    private static void addLabel(Gizmo2DDrawList out, int vertex, Vector3Dd pixel, Vector3Dd outwards,
                                 InputGizmo2DPainter.TextMeasurer measurer)
    {
        final String text = Integer.toString(vertex);
        final Vector3Dd direction = outwards.length() > 0.0 ? outwards : new Vector3Dd(0.0, -1.0, 0.0);
        final double distance = LABEL_GAP +
            Math.abs(direction.x()) * measurer.getTextWidth(text, FONT_SIZE) / 2.0 +
            Math.abs(direction.y()) * measurer.getTextHeight(FONT_SIZE) / 2.0;
        out.addOverlayLabel(pixel.x() + distance * direction.x(), pixel.y() + distance * direction.y(), text, YELLOW,
            FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
    }
}
