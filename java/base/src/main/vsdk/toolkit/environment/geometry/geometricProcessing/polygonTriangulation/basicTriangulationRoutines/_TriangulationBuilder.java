package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

import java.util.ArrayList;
import java.util.TreeMap;
import java.util.TreeSet;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.TriangulationConstraints;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
Builds a `PolygonTriangulation` from triangles given by the positions of their vertices: the
vertices of the polygon and the ones of the constraints come first, and a vertex at the position
of an earlier one takes its index.
*/
public class _TriangulationBuilder {
    private final PolygonTriangulation result;
    private final TreeMap<_PlanarPointKey, Integer> indices;

    // For each triangle, the edges that may be on a segment: bit i for the edge from corner i
    private final ArrayList<Integer> candidateEdges;

    /** Relative distance from a point to a piece under which the point is on it. */
    private static final double PIECE_TOLERANCE = 1.0e-12;

    public _TriangulationBuilder(Polygon2D polygon, TriangulationConstraints constraints,
        _ConstraintArrangement arrangement) {
        result = new PolygonTriangulation(polygon);
        indices = new TreeMap<>();
        candidateEdges = new ArrayList<>();
        for (int i = 0; i < result.getVertexCount(); ++i) {
            Vector2Dd vertex = result.getVertex(i);
            indices.putIfAbsent(new _PlanarPointKey(vertex.x, vertex.y), i);
        }
        int firstConstraintVertex = result.getVertexCount();
        result.setConstraintCounts(constraints.getSegmentCount(), constraints.getPointCount());
        for (int i = 0; i < constraints.getSegmentCount(); ++i) {
            for (int end = 0; end < 2; ++end) {
                if (arrangement.isSegmentVertexInDomain(i, end)) {
                    result.setSegmentVertexIndex(i, end, indexOf(constraints.getSegmentVertex(i, end)));
                }
            }
        }
        for (int i = 0; i < constraints.getPointCount(); ++i) {
            if (arrangement.isPointInDomain(i)) {
                result.setPointVertexIndex(i, indexOf(constraints.getPoint(i)));
            }
        }
        result.setConstraintVertexCount(result.getVertexCount() - firstConstraintVertex);
    }

    /** Index of the vertex at the position, which is added if there is not one yet. */
    public int indexOf(Vector2Dd position) {
        int nextIndex = result.getVertexCount();
        Integer index = indices.putIfAbsent(new _PlanarPointKey(position.x, position.y), nextIndex);
        if (index == null) {
            result.addVertex(position);
            return nextIndex;
        }
        return index;
    }

    /** The vertices must be counterclockwise. Any of its edges may be on a segment. */
    public void addTriangle(Vector2Dd a, Vector2Dd b, Vector2Dd c) {
        addTriangle(a, b, c, 7);
    }

    /** Only the edges of the mask may be on a segment: bit i for the edge from corner i. */
    public void addTriangle(Vector2Dd a, Vector2Dd b, Vector2Dd c, int candidateEdgeMask) {
        int indexA = indexOf(a);
        int indexB = indexOf(b);
        int indexC = indexOf(c);
        result.addTriangle(indexA, indexB, indexC);
        candidateEdges.add(candidateEdgeMask);
    }

    /** The result, with the edges on the boundary and on the pieces marked. */
    public PolygonTriangulation build(ArrayList<_ConstraintPiece> pieces) {
        markEdges(result, pieces, candidateEdges);
        return result;
    }

    private static boolean isOnPiece(Vector2Dd point, _ConstraintPiece piece) {
        Vector2Dd start = piece.getStart();
        Vector2Dd end = piece.getEnd();
        if ((point.x == start.x && point.y == start.y) || (point.x == end.x && point.y == end.y)) {
            return true;
        }
        double dx = end.x - start.x;
        double dy = end.y - start.y;
        double length = Math.sqrt(dx * dx + dy * dy);
        if (length == 0.0) {
            return false;
        }
        double magnitude = Math.max(
            Math.max(Math.abs(start.x), Math.abs(start.y)),
            Math.max(Math.abs(end.x), Math.abs(end.y)));
        double tolerance = PIECE_TOLERANCE * (length + magnitude);
        double px = point.x - start.x;
        double py = point.y - start.y;
        double along = (px * dx + py * dy) / length;
        double across = (dx * py - dy * px) / length;
        return Math.abs(across) <= tolerance && along >= -tolerance && along <= length + tolerance;
    }

    /**
    Marks the triangle edges on the boundary (the ones of only one triangle), and the ones whose
    vertices are on a piece, with its segment. All the edges are candidates.
    */
    public static void markEdges(PolygonTriangulation triangulation, ArrayList<_ConstraintPiece> pieces) {
        ArrayList<Integer> candidateEdges = new ArrayList<>();
        for (int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            candidateEdges.add(7);
        }
        markEdges(triangulation, pieces, candidateEdges);
    }

    private static void markEdges(PolygonTriangulation triangulation, ArrayList<_ConstraintPiece> pieces,
        ArrayList<Integer> candidateEdges) {
        // Directed edges, as start * vertexCount + end
        long vertexCount = triangulation.getVertexCount();
        TreeSet<Long> edges = new TreeSet<>();
        for (int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            for (int corner = 0; corner < 3; ++corner) {
                edges.add(triangulation.getTriangleVertexIndex(triangle, corner) * vertexCount +
                    triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3));
            }
        }
        for (int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            for (int corner = 0; corner < 3; ++corner) {
                int start = triangulation.getTriangleVertexIndex(triangle, corner);
                int end = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
                triangulation.setTriangleEdgeOnBoundary(triangle, corner,
                    !edges.contains(end * vertexCount + start));
                int segment = -1;
                boolean isCandidate = (candidateEdges.get(triangle) & (1 << corner)) != 0;
                for (int i = 0; isCandidate && i < pieces.size(); ++i) {
                    _ConstraintPiece piece = pieces.get(i);
                    if ((segment < 0 || piece.getSegment() < segment) &&
                        isOnPiece(triangulation.getVertex(start), piece) &&
                        isOnPiece(triangulation.getVertex(end), piece)) {
                        segment = piece.getSegment();
                    }
                }
                triangulation.setTriangleEdgeSegment(triangle, corner, segment);
            }
        }
    }
}
