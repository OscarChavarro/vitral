package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
Triangles that cover the interior of a polygon. The vertices of the polygon
come first, loop by loop, so that their indices are the ones of the polygon.
When there are constraints (see `TriangulationConstraints`), the ends of their
segments and their points that lie in the polygon, or on its boundary, follow
them, in that order. The vertices that the triangulation method adds, if any,
come last. A vertex at the position of an earlier one takes its index.
*/
public class PolygonTriangulation {
    private final ArrayList<Vector2Dd> vertices;
    private int inputVertexCount;
    private int constraintVertexCount;

    // Three vertices per triangle
    private final ArrayList<Integer> triangleIndices;

    // Two per segment, and one per point: -1 for the ones outside of the polygon
    private final ArrayList<Integer> segmentVertexIndices;
    private final ArrayList<Integer> pointVertexIndices;

    // One per corner of each triangle, for the edge that starts at it
    private final ArrayList<Integer> triangleEdgeSegments;
    private final ArrayList<Boolean> triangleEdgeBoundaries;

    /** It has the vertices of the polygon, and no triangles. */
    public PolygonTriangulation(Polygon2D polygon) {
        vertices = new ArrayList<>();
        inputVertexCount = 0;
        constraintVertexCount = 0;
        triangleIndices = new ArrayList<>();
        segmentVertexIndices = new ArrayList<>();
        pointVertexIndices = new ArrayList<>();
        triangleEdgeSegments = new ArrayList<>();
        triangleEdgeBoundaries = new ArrayList<>();
        for (int i = 0; i < polygon.getLoops().size(); ++i) {
            List<Vertex2D> loop = polygon.getLoops().get(i).getVertices();
            for (int j = 0; j < loop.size(); ++j) {
                vertices.add(new Vector2Dd(loop.get(j).getX(), loop.get(j).getY()));
            }
        }
        inputVertexCount = vertices.size();
    }

    /** Returns the index of the new vertex. */
    public int addVertex(Vector2Dd vertex) {
        vertices.add(new Vector2Dd(vertex));
        return vertices.size() - 1;
    }

    /** The vertices must be counterclockwise in a y-up coordinate system. */
    public void addTriangle(int vertexIndex0, int vertexIndex1, int vertexIndex2) {
        triangleIndices.add(vertexIndex0);
        triangleIndices.add(vertexIndex1);
        triangleIndices.add(vertexIndex2);
        for (int i = 0; i < 3; ++i) {
            triangleEdgeSegments.add(-1);
            triangleEdgeBoundaries.add(false);
        }
    }

    /** Gives room for the vertex indices of the constraints, all -1. */
    public void setConstraintCounts(int segmentCount, int pointCount) {
        segmentVertexIndices.clear();
        pointVertexIndices.clear();
        for (int i = 0; i < 2 * segmentCount; ++i) {
            segmentVertexIndices.add(-1);
        }
        for (int i = 0; i < pointCount; ++i) {
            pointVertexIndices.add(-1);
        }
    }

    /** The vertices of the constraints are the last ones added before calling it. */
    public void setConstraintVertexCount(int count) {
        constraintVertexCount = count;
    }

    public void setSegmentVertexIndex(int segmentIndex, int end, int vertexIndex) {
        segmentVertexIndices.set(2 * segmentIndex + end, vertexIndex);
    }

    public void setPointVertexIndex(int pointIndex, int vertexIndex) {
        pointVertexIndices.set(pointIndex, vertexIndex);
    }

    public void setTriangleEdgeSegment(int triangleIndex, int corner, int segmentIndex) {
        triangleEdgeSegments.set(3 * triangleIndex + corner, segmentIndex);
    }

    public void setTriangleEdgeOnBoundary(int triangleIndex, int corner, boolean isOnBoundary) {
        triangleEdgeBoundaries.set(3 * triangleIndex + corner, isOnBoundary);
    }

    /** Number of vertices of the polygon. */
    public int getInputVertexCount() {
        return inputVertexCount;
    }

    /** Number of vertices of the constraints, that follow the ones of the polygon. */
    public int getConstraintVertexCount() {
        return constraintVertexCount;
    }

    public int getVertexCount() {
        return vertices.size();
    }

    public int getTriangleCount() {
        return triangleIndices.size() / 3;
    }

    public Vector2Dd getVertex(int vertexIndex) {
        return vertices.get(vertexIndex);
    }

    /** The corner is 0, 1 or 2. */
    public int getTriangleVertexIndex(int triangleIndex, int corner) {
        return triangleIndices.get(3 * triangleIndex + corner);
    }

    public Vector2Dd getTriangleVertex(int triangleIndex, int corner) {
        return vertices.get(getTriangleVertexIndex(triangleIndex, corner));
    }

    /** Positive for counterclockwise triangles. */
    public double computeSignedArea(int triangleIndex) {
        Vector2Dd a = getTriangleVertex(triangleIndex, 0);
        Vector2Dd b = getTriangleVertex(triangleIndex, 1);
        Vector2Dd c = getTriangleVertex(triangleIndex, 2);
        return ((b.x() - a.x()) * (c.y() - a.y()) - (b.y() - a.y()) * (c.x() - a.x())) / 2.0;
    }

    /**
    Vertex at an end (0 for the start, 1 for the end) of a constraint segment,
    or -1 if it lies outside of the polygon.
    */
    public int getSegmentVertexIndex(int segmentIndex, int end) {
        return segmentVertexIndices.get(2 * segmentIndex + end);
    }

    /** Vertex of a constraint point, or -1 if it lies outside of the polygon. */
    public int getPointVertexIndex(int pointIndex) {
        return pointVertexIndices.get(pointIndex);
    }

    /**
    Whether the edge from the corner to the next one (corner + 1, modulo 3) is
    on the boundary of the triangulated region: it is the side of only one
    triangle.
    */
    public boolean isTriangleEdgeOnBoundary(int triangleIndex, int corner) {
        return triangleEdgeBoundaries.get(3 * triangleIndex + corner);
    }

    /**
    Constraint segment on which the edge from the corner to the next one lies,
    the lowest one when several overlap there, or -1.
    */
    public int getTriangleEdgeSegment(int triangleIndex, int corner) {
        return triangleEdgeSegments.get(3 * triangleIndex + corner);
    }
}
