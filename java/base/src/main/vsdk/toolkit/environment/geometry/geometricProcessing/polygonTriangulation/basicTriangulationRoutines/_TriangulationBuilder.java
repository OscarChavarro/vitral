package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.TreeMap;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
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

    // Bounding-volume hierarchy over the pieces. Its boxes conservatively contain
    // every point accepted by isOnPiece, including its endpoint tolerance.
    private static class TriangulationPieceIndex {
        private static class Node {
            private double minX, maxX, minY, maxY;
            private int begin, end;
            private int left, right;

            double getMinX()
            {
                return minX;
            }

            void setMinX(double minX)
            {
                this.minX = minX;
            }

            double getMaxX()
            {
                return maxX;
            }

            void setMaxX(double maxX)
            {
                this.maxX = maxX;
            }

            double getMinY()
            {
                return minY;
            }

            void setMinY(double minY)
            {
                this.minY = minY;
            }

            double getMaxY()
            {
                return maxY;
            }

            void setMaxY(double maxY)
            {
                this.maxY = maxY;
            }

            int getBegin()
            {
                return begin;
            }

            void setBegin(int begin)
            {
                this.begin = begin;
            }

            int getEnd()
            {
                return end;
            }

            void setEnd(int end)
            {
                this.end = end;
            }

            int getLeft()
            {
                return left;
            }

            void setLeft(int left)
            {
                this.left = left;
            }

            int getRight()
            {
                return right;
            }

            void setRight(int right)
            {
                this.right = right;
            }
        }
        private final ArrayList<_ConstraintPiece> pieces;
        /// OWN: part of this object; released with it.
        private final int[] order;
        /// OWN: part of this object; released with it.
        private final Node[] nodes;
        private int count;

        private double center(int index, boolean x) {
            _ConstraintPiece p = pieces.get(index);
            return x ? p.getStart().x() / 2 + p.getEnd().x() / 2 : p.getStart().y() / 2 + p.getEnd().y() / 2;
        }

        private int build(int begin, int end) {
            int index = count++;
            Node node = new Node();
            nodes[index] = node;
            node.setBegin(begin);
            node.setEnd(end);
            node.setLeft(-1);
            node.setRight(-1);
            for (int i = begin; i < end; ++i) {
                _ConstraintPiece p = pieces.get(order[i]);
                Vector2Dd a = p.getStart();
                Vector2Dd b = p.getEnd();
                double dx = b.x() - a.x();
                double dy = b.y() - a.y();
                double length = Math.sqrt(dx * dx + dy * dy);
                double magnitude = Math.max(Math.max(Math.abs(a.x()), Math.abs(a.y())),
                    Math.max(Math.abs(b.x()), Math.abs(b.y())));
                double margin = 2.0e-12 * (length + magnitude);
                double minX = Math.min(a.x(), b.x()) - margin;
                double maxX = Math.max(a.x(), b.x()) + margin;
                double minY = Math.min(a.y(), b.y()) - margin;
                double maxY = Math.max(a.y(), b.y()) + margin;
                if (i == begin) {
                    node.setMinX(minX); node.setMaxX(maxX); node.setMinY(minY); node.setMaxY(maxY);
                }
                else {
                    node.setMinX(Math.min(node.getMinX(), minX)); node.setMaxX(Math.max(node.getMaxX(), maxX));
                    node.setMinY(Math.min(node.getMinY(), minY)); node.setMaxY(Math.max(node.getMaxY(), maxY));
                }
            }
            if (end - begin > 8) {
                boolean x = node.getMaxX() - node.getMinX() >= node.getMaxY() - node.getMinY();
                int middle = begin + (end - begin) / 2;
                int low = begin, high = end - 1;
                while (low < high) {
                    double pivot = center(order[low + (high - low) / 2], x);
                    int i = low, j = high;
                    while (i <= j) {
                        while (center(order[i], x) < pivot) ++i;
                        while (center(order[j], x) > pivot) --j;
                        if (i <= j) {
                            int tmp = order[i]; order[i++] = order[j]; order[j--] = tmp;
                        }
                    }
                    if (middle <= j) high = j;
                    else if (middle >= i) low = i;
                    else break;
                }
                node.setLeft(build(begin, middle));
                node.setRight(build(middle, end));
            }
            return index;
        }

        TriangulationPieceIndex(ArrayList<_ConstraintPiece> values) {
            pieces = values;
            order = new int[values.size()];
            nodes = new Node[2 * values.size() + 1];
            count = 0;
            for (int i = 0; i < values.size(); ++i) order[i] = i;
            if (values.size() > 0) build(0, values.size());
        }
        boolean empty() { return count == 0; }
        boolean contains(int index, Vector2Dd p) {
            Node n = nodes[index];
            return p.x() >= n.getMinX() && p.x() <= n.getMaxX() && p.y() >= n.getMinY() && p.y() <= n.getMaxY();
        }
        int left(int index) { return nodes[index].getLeft(); }
        int right(int index) { return nodes[index].getRight(); }
        int begin(int index) { return nodes[index].getBegin(); }
        int end(int index) { return nodes[index].getEnd(); }
        int piece(int index) { return order[index]; }
    }

    public _TriangulationBuilder(Polygon2D polygon, TriangulationConstraints constraints,
        _ConstraintArrangement arrangement) {
        result = new PolygonTriangulation(polygon);
        indices = new TreeMap<>();
        candidateEdges = new ArrayList<>();
        for (int i = 0; i < result.getVertexCount(); ++i) {
            Vector2Dd vertex = result.getVertex(i);
            indices.putIfAbsent(new _PlanarPointKey(vertex.x(), vertex.y()), i);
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
        Integer index = indices.putIfAbsent(new _PlanarPointKey(position.x(), position.y()), nextIndex);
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
        if ((point.x() == start.x() && point.y() == start.y()) || (point.x() == end.x() && point.y() == end.y())) {
            return true;
        }
        double dx = end.x() - start.x();
        double dy = end.y() - start.y();
        double length = Math.sqrt(dx * dx + dy * dy);
        if (length == 0.0) {
            return false;
        }
        double magnitude = Math.max(
            Math.max(Math.abs(start.x()), Math.abs(start.y())),
            Math.max(Math.abs(end.x()), Math.abs(end.y())));
        double tolerance = PIECE_TOLERANCE * (length + magnitude);
        double px = point.x() - start.x();
        double py = point.y() - start.y();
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
        HashMap<Long, Integer> edges = new HashMap<>();
        for (int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            for (int corner = 0; corner < 3; ++corner) {
                edges.put((long)triangulation.getTriangleVertexIndex(triangle, corner) * vertexCount +
                    triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3), 1);
            }
        }
        TriangulationPieceIndex pieceIndex = new TriangulationPieceIndex(pieces);
        for (int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            for (int corner = 0; corner < 3; ++corner) {
                int start = triangulation.getTriangleVertexIndex(triangle, corner);
                int end = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
                triangulation.setTriangleEdgeOnBoundary(triangle, corner,
                    !edges.containsKey((long)end * vertexCount + start));
                int segment = -1;
                boolean isCandidate = (candidateEdges.get(triangle) & (1 << corner)) != 0;
                ArrayList<Integer> pending = new ArrayList<>();
                if (isCandidate && !pieceIndex.empty()) pending.add(0);
                while (pending.size() > 0) {
                    int node = pending.get(pending.size() - 1);
                    pending.remove(pending.size() - 1);
                    if (!pieceIndex.contains(node, triangulation.getVertex(start)) ||
                        !pieceIndex.contains(node, triangulation.getVertex(end))) continue;
                    if (pieceIndex.left(node) >= 0) {
                        pending.add(pieceIndex.left(node));
                        pending.add(pieceIndex.right(node));
                        continue;
                    }
                    for (int i = pieceIndex.begin(node); i < pieceIndex.end(node); ++i) {
                        _ConstraintPiece piece = pieces.get(pieceIndex.piece(i));
                        if ((segment < 0 || piece.getSegment() < segment) &&
                            isOnPiece(triangulation.getVertex(start), piece) &&
                            isOnPiece(triangulation.getVertex(end), piece)) {
                            segment = piece.getSegment();
                        }
                    }
                }
                triangulation.setTriangleEdgeSegment(triangle, corner, segment);
            }
        }
    }
}
