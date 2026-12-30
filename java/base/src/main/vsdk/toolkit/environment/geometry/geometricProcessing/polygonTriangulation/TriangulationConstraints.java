package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
Segments and points that must be edges and vertices of a triangulation, in the
coordinates of the polygon. They do not change its interior: the parts of a
segment, and the points, that lie outside of the polygon are ignored, and a
closed loop of segments does not make a hole. Segments that cross each other,
or cross the boundary, get a vertex where they do. A zero-length segment is a
point.
*/
public class TriangulationConstraints {
    private final ArrayList<Vector2Dd> segmentStarts;
    private final ArrayList<Vector2Dd> segmentEnds;
    private final ArrayList<Vector2Dd> points;

    public TriangulationConstraints() {
        segmentStarts = new ArrayList<>();
        segmentEnds = new ArrayList<>();
        points = new ArrayList<>();
    }

    /** Returns the index of the new segment. */
    public int addSegment(double x0, double y0, double x1, double y1) {
        segmentStarts.add(new Vector2Dd(x0, y0));
        segmentEnds.add(new Vector2Dd(x1, y1));
        return segmentStarts.size() - 1;
    }

    /** Returns the index of the new point. */
    public int addPoint(double x, double y) {
        points.add(new Vector2Dd(x, y));
        return points.size() - 1;
    }

    /** Whether there are no segments and no points. */
    public boolean isEmpty() {
        return segmentStarts.isEmpty() && points.isEmpty();
    }

    public int getSegmentCount() {
        return segmentStarts.size();
    }

    public Vector2Dd getSegmentStart(int segmentIndex) {
        return segmentStarts.get(segmentIndex);
    }

    public Vector2Dd getSegmentEnd(int segmentIndex) {
        return segmentEnds.get(segmentIndex);
    }

    /** The end is 0 for the start of the segment, and 1 for its end. */
    public Vector2Dd getSegmentVertex(int segmentIndex, int end) {
        return end == 0 ? segmentStarts.get(segmentIndex) : segmentEnds.get(segmentIndex);
    }

    public int getPointCount() {
        return points.size();
    }

    public Vector2Dd getPoint(int pointIndex) {
        return points.get(pointIndex);
    }
}
