package vsdk.toolkit.gui.viewer.doom;

// Java classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineFrame;
import vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.scene.doom.DoomSurface;

/**
The horizontal lines of the 3D model of a map of the Doom engine, to find the one the user points to in a view of the
map: the ones that come from a line of its LINEDEFS lump (DoomMapLineFrame) at each of its heights, and the ones that
only the model has, which are the edges of the polygons of the leaves of the BSP that its partition lines make, and the
edges between the triangles those polygons are drawn with.

pick casts the ray of the pointer against a cylinder around each line, with round ends and a radius of GRAVITY pixels:
the ray meets the cylinder when its least distance to the line is less than the radius. Of all the lines it meets it
gives the one whose axis is the nearest to the ray, in pixels, and not the first one along the ray, so that a line is
picked as it is seen and lines that are near each other do not hide one another. A line of the lump wins an edge of the
model unless that edge is nearer by more than PREFERENCE pixels. The side of the line where the pointer is tells which of
its two oriented edges the user points to; pickSide is for a view of those edges, where the user points beside the line,
so there a line of the lump wins every edge of the model.
*/
public class DoomMapLinePicker
{
    /// The radius of the cylinder around each line, in pixels
    public static final double GRAVITY = 12.0;
    /// How much nearer an edge of the model has to be to be picked instead of a line of the map, in pixels
    public static final double PREFERENCE = 6.0;
    /// The distance in the plan under which a point is on a line, in map units
    public static final double SAME_PLACE = 0.5;

    private final ArrayList<DoomMapLineFrame> frames;
    private final ArrayList<Vector3Dd> edgeStarts;
    private final ArrayList<Vector3Dd> edgeEnds;
    private final ArrayList<Integer> edgeKinds;

    /**
    @param inFrames the frames of all the lines of the map
    */
    public DoomMapLinePicker(ArrayList<DoomMapLineFrame> inFrames)
    {
        frames = inFrames;
        edgeStarts = new ArrayList<Vector3Dd>();
        edgeEnds = new ArrayList<Vector3Dd>();
        edgeKinds = new ArrayList<Integer>();
    }

    /**
    Adds the edges of a floor or a ceiling of the map that only the model has: the sides of its polygon that are not on
    a line of the map, and the diagonals of the triangle fan of its first vertex. The edges of a wall are on its line.
    */
    public void addSurface(DoomSurface surface)
    {
        if ( !surface.isFlat() ) {
            return;
        }
        final ArrayList<Vector3Dd> vertices = surface.getVertices();
        final int count = vertices.size();
        for ( int i = 0; i < count; i++ ) {
            addEdge(DoomMapLinePick.BSP_EDGE, vertices.get(i), vertices.get((i + 1) % count));
        }
        for ( int i = 2; i + 1 < count; i++ ) {
            addEdge(DoomMapLinePick.TRIANGULATION_EDGE, vertices.get(0), vertices.get(i));
        }
    }

    private void addEdge(int kind, Vector3Dd start, Vector3Dd end)
    {
        for ( int i = 0; i < frames.size(); i++ ) {
            if ( isOnLine(frames.get(i), start) && isOnLine(frames.get(i), end) ) {
                return;
            }
        }
        edgeStarts.add(start);
        edgeEnds.add(end);
        edgeKinds.add(kind);
    }

    private static boolean isOnLine(DoomMapLineFrame frame, Vector3Dd point)
    {
        final double startX = frame.getStart().getPosition().x();
        final double startY = frame.getStart().getPosition().y();
        final double alongX = frame.getEnd().getPosition().x() - startX;
        final double alongY = frame.getEnd().getPosition().y() - startY;
        final double squaredLength = alongX * alongX + alongY * alongY;
        double t = 0.0;
        if ( squaredLength > 0.0 ) {
            t = ((point.x() - startX) * alongX + (point.y() - startY) * alongY) / squaredLength;
            t = Math.max(0.0, Math.min(1.0, t));
        }
        final double dx = startX + t * alongX - point.x();
        final double dy = startY + t * alongY - point.y();
        return dx * dx + dy * dy < SAME_PLACE * SAME_PLACE;
    }

    /**
    @param cameraRef the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the nearest line to the pointer, or null when none is near
    */
    /// BORROW: `cameraRef`: valid during the call.
    public DoomMapLinePick pick(Camera cameraRef, double x, double y)
    {
        return pickWith(cameraRef, x, y, PREFERENCE);
    }

    /**
    As pick, but an edge of the model is picked only where no line of the map is near
    */
    /// BORROW: `cameraRef`: valid during the call.
    public DoomMapLinePick pickSide(Camera cameraRef, double x, double y)
    {
        return pickWith(cameraRef, x, y, GRAVITY);
    }

    /// BORROW: `cameraRef`: valid during the call.
    private DoomMapLinePick pickWith(Camera cameraRef, double x, double y, double preference)
    {
        cameraRef.updateVectors();
        final CameraRaySampler sampler = new CameraRaySampler(cameraRef);
        final Ray ray = sampler.generateRay(x, y);
        DoomMapLinePick picked = null;
        double nearest = GRAVITY;

        for ( int i = 0; i < frames.size(); i++ ) {
            final DoomMapLineFrame frame = frames.get(i);
            for ( int j = frame.getHeightCount() - 1; j >= 0; j-- ) {
                final Vector3Dd position = nearestPointOfSegment(ray, pointOf(frame.getStart(), j),
                    pointOf(frame.getEnd(), j));
                final double distance = distanceInPixels(sampler, ray, position);
                if ( distance < nearest ) {
                    nearest = distance;
                    picked = new DoomMapLinePick(DoomMapLinePick.MAP_LINE, frame.getIndex(),
                        sideOf(frame, position, ray), position);
                }
            }
        }
        if ( picked != null ) {
            nearest -= preference;
        }
        for ( int i = 0; i < edgeKinds.size(); i++ ) {
            final Vector3Dd position = nearestPointOfSegment(ray, edgeStarts.get(i), edgeEnds.get(i));
            final double distance = distanceInPixels(sampler, ray, position);
            if ( distance < nearest ) {
                nearest = distance;
                picked = new DoomMapLinePick(edgeKinds.get(i), -1, -1, position);
            }
        }
        return picked;
    }

    /**
    The side of a line where a ray goes through the horizontal plane of a point of it: 0 at its right, 1 at its left
    */
    private static int sideOf(DoomMapLineFrame frame, Vector3Dd position, Ray ray)
    {
        final double alongX = frame.getEnd().getPosition().x() - frame.getStart().getPosition().x();
        final double alongY = frame.getEnd().getPosition().y() - frame.getStart().getPosition().y();
        final Vector3Dd fromRay = position.subtract(ray.getOrigin());
        final Vector3Dd direction = ray.getDirection();
        double t = fromRay.dotProduct(direction);
        if ( Math.abs(direction.z()) > 1.0e-6 ) {
            t = fromRay.z() / direction.z();
        }
        final Vector3Dd away = direction.multiply(t).subtract(fromRay);
        return alongX * away.y() - alongY * away.x() <= 0.0 ? 0 : 1;
    }

    private static Vector3Dd pointOf(DoomMapVertexColumn column, int height)
    {
        return new Vector3Dd(column.getPosition().x(), column.getPosition().y(), column.getHeight(height));
    }

    /**
    The point of a segment that is the nearest to the infinite line of a ray
    */
    private static Vector3Dd nearestPointOfSegment(Ray ray, Vector3Dd start, Vector3Dd end)
    {
        final Vector3Dd along = end.subtract(start);
        final Vector3Dd fromRay = start.subtract(ray.getOrigin());
        // What the segment moves away from the ray, without its part along the ray
        final Vector3Dd across = along.subtract(ray.getDirection().multiply(along.dotProduct(ray.getDirection())));
        final double squaredLength = across.dotProduct(across);
        if ( squaredLength < 1.0e-12 ) {
            return start;
        }
        final double t = Math.max(0.0, Math.min(1.0, -fromRay.dotProduct(across) / squaredLength));
        return start.add(along.multiply(t));
    }

    /**
    The distance from a point to the ray, in the pixels of the view at the depth of the point; a point that is not in
    front of the camera is far from every ray
    */
    private static double distanceInPixels(CameraRaySampler sampler, Ray ray, Vector3Dd point)
    {
        final double depth = point.subtract(sampler.getEyePosition()).dotProduct(sampler.getFront());
        if ( depth <= 0.0 ) {
            return Double.MAX_VALUE;
        }
        double unitsPerPixel = sampler.getViewPlaneHeight() / Math.max(1.0, sampler.getViewportYSize());
        if ( sampler.getProjectionMode() != Camera.PROJECTION_MODE_ORTHOGONAL ) {
            unitsPerPixel *= depth;
        }
        final Vector3Dd fromRay = point.subtract(ray.getOrigin());
        final double alongRay = fromRay.dotProduct(ray.getDirection());
        return fromRay.subtract(ray.getDirection().multiply(alongRay)).length() / unitsPerPixel;
    }
}
