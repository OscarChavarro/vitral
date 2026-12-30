package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.TriangulationConstraints;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._ConstrainedTriangulationPlus2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._MarkDomainInTriangulation;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandleMap;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationCwCcw2;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
Arrangement of the contours of a polygon and of its constraints: the boundary of the interior
(even-odd rule), the parts of the segments that lie in it, and the faces in which they divide
it. It is what `_BoundaryExtractor` does without constraints, which are not counted: they do
not change the interior.
*/
public class _ConstraintArrangement {
    /**
    An edge covered by an odd number of contour edges separates the interior from the exterior.
    `arrangement` keeps, for every edge, the number of contour edges that overlap on it, and the
    lowest segment.
    */
    private static class OddCoverBorder {
        private final _ConstrainedTriangulationPlus2 arrangement;

        OddCoverBorder(_ConstrainedTriangulationPlus2 arrangement) {
            this.arrangement = arrangement;
        }

        boolean isBorder(_HandlePair<_DelaunayMeshFaceBase2, Integer> edge) {
            if (!arrangement.isConstrained(edge)) {
                return false;
            }
            _DelaunayMeshVertexBase2 a = edge.getFirst().vertex(_TriangulationCwCcw2.ccw(edge.getSecond()));
            _DelaunayMeshVertexBase2 b = edge.getFirst().vertex(_TriangulationCwCcw2.cw(edge.getSecond()));
            return arrangement.numberOfEnclosingConstraints(a, b) % 2 == 1;
        }

        int segmentOf(_HandlePair<_DelaunayMeshFaceBase2, Integer> edge) {
            if (!arrangement.isConstrained(edge)) {
                return -1;
            }
            _DelaunayMeshVertexBase2 a = edge.getFirst().vertex(_TriangulationCwCcw2.ccw(edge.getSecond()));
            _DelaunayMeshVertexBase2 b = edge.getFirst().vertex(_TriangulationCwCcw2.cw(edge.getSecond()));
            return arrangement.lowestEnclosingSegment(a, b);
        }

        /** Borders and segments divide the interior in faces. */
        boolean isSeparator(_HandlePair<_DelaunayMeshFaceBase2, Integer> edge) {
            return isBorder(edge) || segmentOf(edge) >= 0;
        }
    }

    private final ArrayList<_BoundaryEdge> boundary;
    private final ArrayList<_ConstraintPiece> pieces;
    private final ArrayList<_BoundaryEdge> interiorEdges;
    private final ArrayList<Vector2Dd> interiorPoints;
    private final ArrayList<Boolean> segmentVerticesInDomain;
    private final ArrayList<Boolean> pointsInDomain;

    // Faces, as their loops one after the other: the vertices of a loop end at its entry of
    // loopEnds, and the loops of a face at its entry of faceEnds.
    private final ArrayList<Vector2Dd> loopVertices;
    private final ArrayList<Integer> loopEnds;
    private final ArrayList<Integer> faceEnds;

    private static void insertContours(Polygon2D polygon, _ConstrainedTriangulationPlus2 arrangement) {
        for (int i = 0; i < polygon.getLoops().size(); ++i) {
            List<Vertex2D> loop = polygon.getLoops().get(i).getVertices();
            ArrayList<_DelaunayMeshVertexBase2> handles = new ArrayList<>();
            for (int j = 0; j < loop.size(); ++j) {
                handles.add(arrangement.insert(new Vector2Dd(loop.get(j).getX(), loop.get(j).getY())));
            }
            for (int j = 0; j < handles.size(); ++j) {
                _DelaunayMeshVertexBase2 next = handles.get((j + 1) % handles.size());
                if (handles.get(j) != next) {
                    arrangement.insertConstraint(handles.get(j), next);
                }
            }
        }
    }

    /** Every vertex of a face in the domain is in the interior or on the boundary. */
    private static void markVerticesInDomain(_ConstrainedTriangulationPlus2 arrangement,
        _HandleMap<_DelaunayMeshVertexBase2, Boolean> inDomain) {
        for (_DelaunayMeshFaceBase2 face : arrangement.finiteFaceHandles()) {
            if (face.isInDomain()) {
                for (int i = 0; i < 3; ++i) {
                    inDomain.set(face.vertex(i), true);
                }
            }
        }
    }

    public _ConstraintArrangement(Polygon2D polygon, TriangulationConstraints constraints) {
        boundary = new ArrayList<>();
        pieces = new ArrayList<>();
        interiorEdges = new ArrayList<>();
        interiorPoints = new ArrayList<>();
        segmentVerticesInDomain = new ArrayList<>();
        pointsInDomain = new ArrayList<>();
        loopVertices = new ArrayList<>();
        loopEnds = new ArrayList<>();
        faceEnds = new ArrayList<>();

        _ConstrainedTriangulationPlus2 arrangement = new _ConstrainedTriangulationPlus2();
        insertContours(polygon, arrangement);
        ArrayList<_DelaunayMeshVertexBase2> segmentVertices = new ArrayList<>();
        for (int i = 0; i < constraints.getSegmentCount(); ++i) {
            _DelaunayMeshVertexBase2 start = arrangement.insert(constraints.getSegmentStart(i));
            _DelaunayMeshVertexBase2 end = arrangement.insert(constraints.getSegmentEnd(i));
            arrangement.insertSegmentConstraint(start, end, i);
            segmentVertices.add(start);
            segmentVertices.add(end);
        }
        ArrayList<_DelaunayMeshVertexBase2> pointVertices = new ArrayList<>();
        for (int i = 0; i < constraints.getPointCount(); ++i) {
            pointVertices.add(arrangement.insert(constraints.getPoint(i)));
        }

        OddCoverBorder borders = new OddCoverBorder(arrangement);
        if (arrangement.dimension() == 2) {
            _MarkDomainInTriangulation.markDomainInTriangulation(arrangement, borders::isBorder);
        }
        else {
            for (_DelaunayMeshFaceBase2 face : arrangement.allFaceHandles()) {
                face.setInDomain(false);
            }
        }

        _HandleMap<_DelaunayMeshVertexBase2, Boolean> verticesInDomain = new _HandleMap<>(() -> false);
        markVerticesInDomain(arrangement, verticesInDomain);
        for (int i = 0; i < segmentVertices.size(); ++i) {
            segmentVerticesInDomain.add(verticesInDomain.get(segmentVertices.get(i)));
        }
        // A segment of zero length is a point
        for (int i = 0; i < segmentVertices.size(); i += 2) {
            if (segmentVertices.get(i) == segmentVertices.get(i + 1) && verticesInDomain.get(segmentVertices.get(i))) {
                interiorPoints.add(segmentVertices.get(i).point());
            }
        }
        for (int i = 0; i < pointVertices.size(); ++i) {
            boolean isInDomain = verticesInDomain.get(pointVertices.get(i));
            pointsInDomain.add(isInDomain);
            if (isInDomain) {
                interiorPoints.add(pointVertices.get(i).point());
            }
        }
        if (arrangement.dimension() < 2) {
            return;
        }

        for (_HandlePair<_DelaunayMeshFaceBase2, Integer> edge : arrangement.finiteEdges()) {
            Vector2Dd a = edge.getFirst().vertex(_TriangulationCwCcw2.ccw(edge.getSecond())).point();
            Vector2Dd b = edge.getFirst().vertex(_TriangulationCwCcw2.cw(edge.getSecond())).point();
            boolean isBorder = borders.isBorder(edge);
            if (isBorder) {
                boundary.add(new _BoundaryEdge(a, b));
            }
            int segment = borders.segmentOf(edge);
            _DelaunayMeshFaceBase2 neighbor = edge.getFirst().neighbor(edge.getSecond());
            if (segment >= 0 && (edge.getFirst().isInDomain() || neighbor.isInDomain())) {
                pieces.add(new _ConstraintPiece(a, b, segment, isBorder));
                if (!isBorder) {
                    interiorEdges.add(new _BoundaryEdge(a, b));
                }
            }
        }

        // Faces: the regions of the domain that the separators enclose
        _HandleMap<_DelaunayMeshFaceBase2, Integer> regions = new _HandleMap<>(() -> -1);
        ArrayList<_DelaunayMeshFaceBase2> regionFaces = new ArrayList<>();
        ArrayList<Integer> regionEnds = new ArrayList<>();
        for (_DelaunayMeshFaceBase2 start : arrangement.finiteFaceHandles()) {
            if (!start.isInDomain() || regions.get(start) >= 0) {
                continue;
            }
            int region = regionEnds.size();
            regions.set(start, region);
            ArrayList<_DelaunayMeshFaceBase2> pending = new ArrayList<>();
            pending.add(start);
            while (!pending.isEmpty()) {
                _DelaunayMeshFaceBase2 face = pending.get(pending.size() - 1);
                pending.remove(pending.size() - 1);
                regionFaces.add(face);
                for (int i = 0; i < 3; ++i) {
                    _DelaunayMeshFaceBase2 neighbor = face.neighbor(i);
                    if (!borders.isSeparator(new _HandlePair<>(face, i)) && regions.get(neighbor) < 0) {
                        regions.set(neighbor, region);
                        pending.add(neighbor);
                    }
                }
            }
            regionEnds.add(regionFaces.size());
        }

        // The loops of a region follow the separators that have another region at their right.
        // At each vertex, the next separator is the first one found turning clockwise.
        _HandleMap<_DelaunayMeshFaceBase2, Integer> visitedEdges = new _HandleMap<>(() -> 0);
        int first = 0;
        for (int region = 0; region < regionEnds.size(); ++region) {
            for (int k = first; k < regionEnds.get(region); ++k) {
                _DelaunayMeshFaceBase2 face = regionFaces.get(k);
                for (int i = 0; i < 3; ++i) {
                    boolean isLoopEdge = borders.isSeparator(new _HandlePair<>(face, i)) &&
                        regions.get(face.neighbor(i)) != region;
                    if (!isLoopEdge || (visitedEdges.get(face) & (1 << i)) != 0) {
                        continue;
                    }
                    _DelaunayMeshFaceBase2 current = face;
                    int edgeIndex = i;
                    do {
                        visitedEdges.set(current, visitedEdges.get(current) | (1 << edgeIndex));
                        loopVertices.add(current.vertex(_TriangulationCwCcw2.ccw(edgeIndex)).point());
                        _DelaunayMeshVertexBase2 vertex = current.vertex(_TriangulationCwCcw2.cw(edgeIndex));
                        int vertexIndex = current.index(vertex);
                        while (true) {
                            int next = _TriangulationCwCcw2.cw(vertexIndex);
                            if (borders.isSeparator(new _HandlePair<>(current, next)) &&
                                regions.get(current.neighbor(next)) != region) {
                                edgeIndex = next;
                                break;
                            }
                            current = current.neighbor(next);
                            vertexIndex = current.index(vertex);
                        }
                    } while (current != face || edgeIndex != i);
                    loopEnds.add(loopVertices.size());
                }
            }
            faceEnds.add(loopEnds.size());
            first = regionEnds.get(region);
        }
    }

    /** Empty if the polygon has no interior. */
    public ArrayList<_BoundaryEdge> getBoundary() {
        return boundary;
    }

    /** Parts of segments in the interior or on the boundary. */
    public ArrayList<_ConstraintPiece> getPieces() {
        return pieces;
    }

    /** The pieces that are not on the boundary, and the points in the interior or on the boundary. */
    public _InteriorConstraints getInteriorConstraints() {
        return new _InteriorConstraints(interiorEdges, interiorPoints);
    }

    public boolean isSegmentVertexInDomain(int segmentIndex, int end) {
        return segmentVerticesInDomain.get(2 * segmentIndex + end);
    }

    public boolean isPointInDomain(int pointIndex) {
        return pointsInDomain.get(pointIndex);
    }

    /**
    Faces of the interior divided by the segments. A part of a segment that does not separate
    two faces, and a point inside of a face, do not change them.
    */
    public int getFaceCount() {
        return faceEnds.size();
    }

    /**
    Adds the loops of the face to the polygon, which must be new. The region is at the left of
    each loop: the outer one is counterclockwise and the ones of the holes are clockwise.
    */
    public void buildFacePolygon(int faceIndex, Polygon2D polygon) {
        int firstLoop = faceIndex == 0 ? 0 : faceEnds.get(faceIndex - 1);
        for (int loop = firstLoop; loop < faceEnds.get(faceIndex); ++loop) {
            if (loop > firstLoop) {
                polygon.nextLoop();
            }
            int firstVertex = loop == 0 ? 0 : loopEnds.get(loop - 1);
            for (int i = firstVertex; i < loopEnds.get(loop); ++i) {
                polygon.addVertex(loopVertices.get(i).x(), loopVertices.get(i).y());
            }
        }
    }
}
