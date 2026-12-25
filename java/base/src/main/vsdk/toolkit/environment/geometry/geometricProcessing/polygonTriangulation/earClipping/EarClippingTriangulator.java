package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.earClipping;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.TriangulationConstraints;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedFaceTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._TriangulationBuilder;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.contourHierarchy._FilledRegion;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.contourHierarchy._FilledRegionFinder;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.contourHierarchy._IndexedVertex;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
Ear clipping [MEIS1975]. The holes are joined first to the outer contour with
bridges [EBER2002], and then the ears of the resulting contour are cut one by
one. It does not add vertices. The contours of the polygon must not cross,
overlap or touch each other, or themselves: a VSDKFatalException is thrown if
that does not allow to finish, but not all the invalid polygons are detected.

It is simpler than the MonotoneDecompositionTriangulator, but it is slower with
many vertices: up to O(n^3) against O(n log* n).
*/
public class EarClippingTriangulator implements PolygonTriangulator {
    private static final double EPSILON = 1.0e-9;

    /**
    Resulting triangle. The three fields are 0-based indices into the input
    polygon vertices, taken in the order the contours are traversed (all loops
    concatenated, first loop first).
    */
    public static final class Triangle {
        private final int point0;
        private final int point1;
        private final int point2;

        public Triangle(int point0, int point1, int point2) {
            this.point0 = point0;
            this.point1 = point1;
            this.point2 = point2;
        }

        public int getPoint0() {
            return point0;
        }

        public int getPoint1() {
            return point1;
        }

        public int getPoint2() {
            return point2;
        }
    }

    @Override
    public PolygonTriangulation triangulate(Polygon2D input) {
        ArrayList<Triangle> triangles = new ArrayList<>();
        triangulate(input, triangles);

        PolygonTriangulation triangulation = new PolygonTriangulation(input);
        for (Triangle triangle : triangles) {
            triangulation.addTriangle(triangle.getPoint0(), triangle.getPoint1(), triangle.getPoint2());
        }
        _TriangulationBuilder.markEdges(triangulation, new ArrayList<>());
        return triangulation;
    }

    /**
    The interior is divided in faces along the segments, and each face is
    triangulated. Parts of segments that do not separate two faces, and points
    inside of a face, are ignored.
    */
    @Override
    public PolygonTriangulation triangulate(Polygon2D input, TriangulationConstraints constraints) {
        if (constraints.isEmpty()) {
            return triangulate(input);
        }
        return _ConstrainedFaceTriangulator.triangulate(this, input, constraints);
    }

    /**
    @param output receives the triangles, instead of its previous content
    @return number of triangles
    */
    public int triangulate(Polygon2D input, List<Triangle> output) {
        output.clear();
        for (_FilledRegion region : _FilledRegionFinder.find(input)) {
            if (!triangulateFilledRegion(region, output)) {
                output.clear();
                throw new VSDKFatalException(
                    "The polygon has contours that cross, overlap or touch");
            }
        }
        return output.size();
    }

    private static boolean triangulateFilledRegion(_FilledRegion region, List<Triangle> output) {
        List<_IndexedVertex> polygon = region.getOuter();
        ArrayList<List<_IndexedVertex>> remainingHoles = new ArrayList<>(region.getHoles());
        while (!remainingHoles.isEmpty()) {
            int nextHoleIndex = findRightmostHoleIndex(remainingHoles);
            List<_IndexedVertex> hole = remainingHoles.remove(nextHoleIndex);
            polygon = bridgeHoleIntoPolygon(polygon, hole, remainingHoles);
            if (polygon == null) {
                return false;
            }
        }

        return earClipSimplePolygon(polygon, output);
    }

    private static int findRightmostHoleIndex(ArrayList<List<_IndexedVertex>> holes) {
        int bestHoleIndex = 0;
        _IndexedVertex bestVertex = null;

        for (int holeIndex = 0; holeIndex < holes.size(); holeIndex++) {
            _IndexedVertex candidate = holes.get(holeIndex).get(findRightmostVertexIndex(holes.get(holeIndex)));
            if (bestVertex == null ||
                candidate.getX() > bestVertex.getX() + EPSILON ||
                (Math.abs(candidate.getX() - bestVertex.getX()) <= EPSILON && candidate.getY() < bestVertex.getY())) {
                bestVertex = candidate;
                bestHoleIndex = holeIndex;
            }
        }

        return bestHoleIndex;
    }

    private static List<_IndexedVertex> bridgeHoleIntoPolygon(
        List<_IndexedVertex> polygon,
        List<_IndexedVertex> hole,
        ArrayList<List<_IndexedVertex>> remainingHoles)
    {
        int holeVertexIndex = findRightmostVertexIndex(hole);
        _IndexedVertex holeVertex = hole.get(holeVertexIndex);
        int bridgePolygonVertexIndex = findVisibleBridgeVertex(
            polygon, hole, holeVertexIndex, remainingHoles);

        if (bridgePolygonVertexIndex < 0) {
            return null;
        }

        ArrayList<_IndexedVertex> merged = new ArrayList<>();
        for (int i = 0; i <= bridgePolygonVertexIndex; i++) {
            merged.add(polygon.get(i));
        }

        merged.add(holeVertex);
        for (int offset = 1; offset < hole.size(); offset++) {
            int index = (holeVertexIndex + offset) % hole.size();
            merged.add(hole.get(index));
        }
        merged.add(holeVertex);

        for (int i = bridgePolygonVertexIndex; i < polygon.size(); i++) {
            merged.add(polygon.get(i));
        }

        return _FilledRegionFinder.removeConsecutiveDuplicates(merged);
    }

    private static int findVisibleBridgeVertex(
        List<_IndexedVertex> polygon,
        List<_IndexedVertex> hole,
        int holeVertexIndex,
        ArrayList<List<_IndexedVertex>> remainingHoles)
    {
        _IndexedVertex holeVertex = hole.get(holeVertexIndex);
        int bestPolygonVertexIndex = -1;
        double bestDistanceSquared = Double.POSITIVE_INFINITY;

        for (int polygonVertexIndex = 0; polygonVertexIndex < polygon.size(); polygonVertexIndex++) {
            _IndexedVertex polygonVertex = polygon.get(polygonVertexIndex);
            if (!startsInsidePolygon(polygon, polygonVertexIndex, holeVertex)) {
                continue;
            }
            if (segmentCrossesBoundary(holeVertex, polygonVertex, polygon, polygonVertexIndex, hole, holeVertexIndex)) {
                continue;
            }

            boolean crossesRemainingHole = false;
            for (List<_IndexedVertex> remainingHole : remainingHoles) {
                if (segmentCrossesAnyEdge(holeVertex, polygonVertex, remainingHole, -1)) {
                    crossesRemainingHole = true;
                    break;
                }
            }
            if (crossesRemainingHole) {
                continue;
            }

            double midX = (holeVertex.getX() + polygonVertex.getX()) * 0.5;
            double midY = (holeVertex.getY() + polygonVertex.getY()) * 0.5;
            if (!_FilledRegionFinder.containsPoint(polygon, midX, midY)) {
                continue;
            }
            if (_FilledRegionFinder.containsPoint(hole, midX, midY)) {
                continue;
            }

            double distanceSquared = squaredDistance(holeVertex, polygonVertex);
            if (distanceSquared < bestDistanceSquared) {
                bestDistanceSquared = distanceSquared;
                bestPolygonVertexIndex = polygonVertexIndex;
            }
        }

        return bestPolygonVertexIndex;
    }

    /**
    A vertex with a previous bridge is repeated in the polygon. Each copy has
    its own piece of the interior around it, so the new bridge has to leave
    from the copy whose piece it goes through. The polygon is
    counterclockwise.
    */
    private static boolean startsInsidePolygon(
        List<_IndexedVertex> polygon,
        int vertexIndex,
        _IndexedVertex target)
    {
        _IndexedVertex previous = polygon.get((vertexIndex + polygon.size() - 1) % polygon.size());
        _IndexedVertex current = polygon.get(vertexIndex);
        _IndexedVertex next = polygon.get((vertexIndex + 1) % polygon.size());
        boolean leftOfNext = cross(current, next, target) > EPSILON;
        boolean leftOfPrevious = cross(previous, current, target) > EPSILON;

        if (cross(previous, current, next) >= 0.0) {
            return leftOfNext && leftOfPrevious;
        }
        return leftOfNext || leftOfPrevious;
    }

    private static boolean segmentCrossesBoundary(
        _IndexedVertex a,
        _IndexedVertex b,
        List<_IndexedVertex> polygon,
        int polygonVertexIndex,
        List<_IndexedVertex> hole,
        int holeVertexIndex)
    {
        if (segmentCrossesAnyEdge(a, b, polygon, polygonVertexIndex)) {
            return true;
        }

        return segmentCrossesAnyEdge(a, b, hole, holeVertexIndex);
    }

    private static boolean segmentCrossesAnyEdge(
        _IndexedVertex a,
        _IndexedVertex b,
        List<_IndexedVertex> boundary,
        int allowedVertexIndex)
    {
        for (int i = 0; i < boundary.size(); i++) {
            _IndexedVertex edgeStart = boundary.get(i);
            _IndexedVertex edgeEnd = boundary.get((i + 1) % boundary.size());

            if (!_FilledRegionFinder.samePoint(a, edgeStart) && !_FilledRegionFinder.samePoint(b, edgeStart) &&
                _FilledRegionFinder.pointOnSegment(edgeStart.getX(), edgeStart.getY(), a, b)) {
                return true;
            }

            if (allowedVertexIndex >= 0) {
                if (edgeStart.getOriginalIndex() == boundary.get(allowedVertexIndex).getOriginalIndex() ||
                    edgeEnd.getOriginalIndex() == boundary.get(allowedVertexIndex).getOriginalIndex()) {
                    continue;
                }
            }

            if (segmentsIntersectProperly(a, b, edgeStart, edgeEnd)) {
                return true;
            }
        }
        return false;
    }

    private static boolean earClipSimplePolygon(
        List<_IndexedVertex> polygon,
        List<Triangle> output)
    {
        ArrayList<_IndexedVertex> work = new ArrayList<>(_FilledRegionFinder.removeConsecutiveDuplicates(polygon));
        simplifyCollinearVertices(work);
        if (work.size() < 3) {
            return true;
        }

        if (_FilledRegionFinder.signedArea(work) < 0.0) {
            Collections.reverse(work);
        }

        int guard = work.size() * work.size();
        while (work.size() > 3 && guard-- > 0) {
            boolean clippedEar = false;

            for (int i = 0; i < work.size(); i++) {
                _IndexedVertex previous = work.get((i + work.size() - 1) % work.size());
                _IndexedVertex current = work.get(i);
                _IndexedVertex next = work.get((i + 1) % work.size());

                double areaTwice = cross(previous, current, next);
                if (areaTwice <= EPSILON) {
                    continue;
                }
                if (hasRepeatedVertex(previous, current, next)) {
                    continue;
                }

                boolean containsOtherVertex = false;
                for (int j = 0; j < work.size(); j++) {
                    if (j == i || j == (i + 1) % work.size() || j == (i + work.size() - 1) % work.size()) {
                        continue;
                    }

                    _IndexedVertex other = work.get(j);
                    if (pointInTriangle(previous, current, next, other)) {
                        containsOtherVertex = true;
                        break;
                    }
                }
                if (containsOtherVertex) {
                    continue;
                }

                output.add(new Triangle(
                    previous.getOriginalIndex(),
                    current.getOriginalIndex(),
                    next.getOriginalIndex()));
                work.remove(i);
                simplifyCollinearVertices(work);
                clippedEar = true;
                break;
            }

            if (!clippedEar) {
                return false;
            }
        }

        if (work.size() == 3 && !hasRepeatedVertex(work.get(0), work.get(1), work.get(2)) &&
            Math.abs(cross(work.get(0), work.get(1), work.get(2))) > EPSILON) {
            output.add(new Triangle(
                work.get(0).getOriginalIndex(),
                work.get(1).getOriginalIndex(),
                work.get(2).getOriginalIndex()));
            return true;
        }

        return work.isEmpty() || work.size() < 3;
    }

    private static boolean hasRepeatedVertex(
        _IndexedVertex a,
        _IndexedVertex b,
        _IndexedVertex c)
    {
        return a.getOriginalIndex() == b.getOriginalIndex() ||
            b.getOriginalIndex() == c.getOriginalIndex() ||
            a.getOriginalIndex() == c.getOriginalIndex();
    }

    private static void simplifyCollinearVertices(ArrayList<_IndexedVertex> polygon) {
        boolean removed;
        do {
            removed = false;
            if (polygon.size() <= 3) {
                return;
            }
            for (int i = 0; i < polygon.size(); i++) {
                _IndexedVertex previous = polygon.get((i + polygon.size() - 1) % polygon.size());
                _IndexedVertex current = polygon.get(i);
                _IndexedVertex next = polygon.get((i + 1) % polygon.size());
                if (_FilledRegionFinder.samePoint(previous, current) || _FilledRegionFinder.samePoint(current, next)) {
                    polygon.remove(i);
                    removed = true;
                    break;
                }
            }
        }
        while (removed);
    }

    private static int findRightmostVertexIndex(List<_IndexedVertex> contour) {
        int bestIndex = 0;
        _IndexedVertex bestVertex = contour.get(0);
        for (int i = 1; i < contour.size(); i++) {
            _IndexedVertex candidate = contour.get(i);
            if (candidate.getX() > bestVertex.getX() + EPSILON ||
                (Math.abs(candidate.getX() - bestVertex.getX()) <= EPSILON && candidate.getY() < bestVertex.getY())) {
                bestVertex = candidate;
                bestIndex = i;
            }
        }
        return bestIndex;
    }

    private static boolean pointInTriangle(
        _IndexedVertex a,
        _IndexedVertex b,
        _IndexedVertex c,
        _IndexedVertex p)
    {
        if (_FilledRegionFinder.samePoint(a, p) || _FilledRegionFinder.samePoint(b, p) || _FilledRegionFinder.samePoint(c, p)) {
            return false;
        }

        double ab = cross(a, b, p);
        double bc = cross(b, c, p);
        double ca = cross(c, a, p);

        boolean hasNegative = ab < -EPSILON || bc < -EPSILON || ca < -EPSILON;
        boolean hasPositive = ab > EPSILON || bc > EPSILON || ca > EPSILON;
        return !(hasNegative && hasPositive);
    }

    private static double cross(_IndexedVertex a, _IndexedVertex b, _IndexedVertex c) {
        return (b.getX() - a.getX()) * (c.getY() - a.getY()) - (b.getY() - a.getY()) * (c.getX() - a.getX());
    }

    private static double squaredDistance(_IndexedVertex a, _IndexedVertex b) {
        double dx = a.getX() - b.getX();
        double dy = a.getY() - b.getY();
        return dx * dx + dy * dy;
    }

    private static boolean segmentsIntersectProperly(
        _IndexedVertex a,
        _IndexedVertex b,
        _IndexedVertex c,
        _IndexedVertex d)
    {
        if (_FilledRegionFinder.samePoint(a, c) || _FilledRegionFinder.samePoint(a, d) || _FilledRegionFinder.samePoint(b, c) || _FilledRegionFinder.samePoint(b, d)) {
            return false;
        }

        double abC = cross(a, b, c);
        double abD = cross(a, b, d);
        double cdA = cross(c, d, a);
        double cdB = cross(c, d, b);

        if (Math.abs(abC) <= EPSILON && Math.abs(abD) <= EPSILON &&
            Math.abs(cdA) <= EPSILON && Math.abs(cdB) <= EPSILON) {
            return rangesOverlap(a.getX(), b.getX(), c.getX(), d.getX()) && rangesOverlap(a.getY(), b.getY(), c.getY(), d.getY());
        }

        return ((abC > EPSILON && abD < -EPSILON) || (abC < -EPSILON && abD > EPSILON)) &&
            ((cdA > EPSILON && cdB < -EPSILON) || (cdA < -EPSILON && cdB > EPSILON));
    }

    private static boolean rangesOverlap(double a0, double a1, double b0, double b1) {
        double minA = Math.min(a0, a1);
        double maxA = Math.max(a0, a1);
        double minB = Math.min(b0, b1);
        double maxB = Math.max(b0, b1);
        return Math.max(minA, minB) <= Math.min(maxA, maxB) + EPSILON;
    }
}
