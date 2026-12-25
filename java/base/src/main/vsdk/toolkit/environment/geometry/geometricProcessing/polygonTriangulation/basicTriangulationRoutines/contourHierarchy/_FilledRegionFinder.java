package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.contourHierarchy;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.surface.polygon._Polygon2DContour;

/**
Finds the pieces of the interior of a polygon from the nesting of its contours.
*/
public final class _FilledRegionFinder {
    private static final double EPSILON = 1.0e-9;
    private static final double MINIMUM_SIZE = 1024.0;
    private static final double MAXIMUM_COORDINATE = 268435456.0;

    private _FilledRegionFinder() {}

    /**
    A contour inside of another one is a hole, and so on alternately. The
    contours without area are ignored.
    */
    public static ArrayList<_FilledRegion> find(Polygon2D polygon) {
        ArrayList<_ContourData> contours = flattenContours(polygon);
        classifyContourHierarchy(contours);

        ArrayList<_FilledRegion> regions = new ArrayList<>();
        for (_ContourData contour : contours) {
            if ((contour.getDepth() % 2) == 0) {
                continue;
            }
            _FilledRegion region = new _FilledRegion(prepareContour(contour, true));
            if (region.getOuter().size() < 3) {
                continue;
            }
            for (int childIndex : contour.getChildContours()) {
                List<_IndexedVertex> hole = prepareContour(contours.get(childIndex), false);
                if (hole.size() >= 3) {
                    region.getHoles().add(hole);
                }
            }
            regions.add(region);
        }
        return regions;
    }

    private static List<_IndexedVertex> prepareContour(
        _ContourData contour, boolean isCounterClockwise)
    {
        List<_IndexedVertex> vertices = new ArrayList<>(contour.getVertices());
        normalizeOrientation(vertices, isCounterClockwise);
        return removeConsecutiveDuplicates(vertices);
    }

    /**
    The triangulators compare the coordinates with fixed tolerances, so the
    contours are scaled to a similar size.
    @return power of two, so that the scaled coordinates are exact
    */
    private static double computeScale(Polygon2D input) {
        double minimumX = Double.MAX_VALUE;
        double maximumX = -Double.MAX_VALUE;
        double minimumY = Double.MAX_VALUE;
        double maximumY = -Double.MAX_VALUE;
        /// BORROW: element of a list; valid in this method.
        for (_Polygon2DContour contourRef : input.getLoops()) {
            for (Vertex2D vertex : contourRef.getVertices()) {
                minimumX = Math.min(minimumX, vertex.getX());
                maximumX = Math.max(maximumX, vertex.getX());
                minimumY = Math.min(minimumY, vertex.getY());
                maximumY = Math.max(maximumY, vertex.getY());
            }
        }
        double size = Math.max(maximumX - minimumX, maximumY - minimumY);
        double farthest = Math.max(
            Math.max(Math.abs(minimumX), Math.abs(maximumX)),
            Math.max(Math.abs(minimumY), Math.abs(maximumY)));
        if (!(size > 0.0) || farthest == Double.POSITIVE_INFINITY) {
            return 1.0;
        }

        double scale = 1.0;
        while (scale * size < MINIMUM_SIZE && scale * farthest < MAXIMUM_COORDINATE) {
            scale *= 2.0;
        }
        while (scale * farthest > MAXIMUM_COORDINATE) {
            scale *= 0.5;
        }
        return scale;
    }

    private static ArrayList<_ContourData> flattenContours(Polygon2D input) {
        double scale = computeScale(input);
        ArrayList<_ContourData> contours = new ArrayList<>();
        int flattenedIndex = 0;

        /// BORROW: element of a list; valid in this method.
        for (_Polygon2DContour loopRef : input.getLoops()) {
            if (loopRef.getVertices().isEmpty()) {
                continue;
            }

            _ContourData contour = new _ContourData();
            for (Vertex2D vertex : loopRef.getVertices()) {
                contour.getVertices().add(new _IndexedVertex(
                    scale * vertex.getX(), scale * vertex.getY(), flattenedIndex++));
            }
            contour.setSignedArea(signedArea(contour.getVertices()));
            if (Math.abs(contour.getSignedArea()) > EPSILON) {
                contours.add(contour);
            }
        }

        return contours;
    }

    private static void classifyContourHierarchy(ArrayList<_ContourData> contours) {
        for (int i = 0; i < contours.size(); i++) {
            _ContourData contour = contours.get(i);
            _IndexedVertex probe = contour.getVertices().get(0);
            double bestContainerArea = Double.POSITIVE_INFINITY;

            for (int j = 0; j < contours.size(); j++) {
                if (i == j) {
                    continue;
                }

                _ContourData candidate = contours.get(j);
                double candidateAbsArea = Math.abs(candidate.getSignedArea());
                if (candidateAbsArea <= Math.abs(contour.getSignedArea()) + EPSILON) {
                    continue;
                }

                if (containsPoint(candidate.getVertices(), probe.getX(), probe.getY())) {
                    if (candidateAbsArea < bestContainerArea) {
                        bestContainerArea = candidateAbsArea;
                        contour.setParentContour(j);
                    }
                }
            }
        }

        for (int i = 0; i < contours.size(); i++) {
            computeDepth(contours, i);
        }

        for (int i = 0; i < contours.size(); i++) {
            int parentIndex = contours.get(i).getParentContour();
            if (parentIndex >= 0) {
                contours.get(parentIndex).getChildContours().add(i);
            }
        }
    }

    private static int computeDepth(ArrayList<_ContourData> contours, int contourIndex) {
        _ContourData contour = contours.get(contourIndex);
        if (contour.getDepth() >= 0) {
            return contour.getDepth();
        }
        if (contour.getParentContour() < 0) {
            contour.setDepth(1);
        }
        else {
            contour.setDepth(computeDepth(contours, contour.getParentContour()) + 1);
        }
        return contour.getDepth();
    }

    private static void normalizeOrientation(List<_IndexedVertex> vertices, boolean wantCounterClockwise) {
        double area = signedArea(vertices);
        if ((wantCounterClockwise && area < 0.0) || (!wantCounterClockwise && area > 0.0)) {
            Collections.reverse(vertices);
        }
    }

    public static boolean containsPoint(List<_IndexedVertex> contour, double x, double y) {
        boolean inside = false;
        for (int i = 0, j = contour.size() - 1; i < contour.size(); j = i++) {
            _IndexedVertex a = contour.get(i);
            _IndexedVertex b = contour.get(j);

            if (pointOnSegment(x, y, a, b)) {
                return true;
            }

            boolean intersects = ((a.getY() > y) != (b.getY() > y)) &&
                (x < (b.getX() - a.getX()) * (y - a.getY()) / (b.getY() - a.getY()) + a.getX());
            if (intersects) {
                inside = !inside;
            }
        }
        return inside;
    }

    public static boolean pointOnSegment(double x, double y, _IndexedVertex a, _IndexedVertex b) {
        double areaTwice = (b.getX() - a.getX()) * (y - a.getY()) - (b.getY() - a.getY()) * (x - a.getX());
        if (Math.abs(areaTwice) > EPSILON) {
            return false;
        }

        return x >= Math.min(a.getX(), b.getX()) - EPSILON &&
            x <= Math.max(a.getX(), b.getX()) + EPSILON &&
            y >= Math.min(a.getY(), b.getY()) - EPSILON &&
            y <= Math.max(a.getY(), b.getY()) + EPSILON;
    }

    public static boolean samePoint(_IndexedVertex a, _IndexedVertex b) {
        return Math.abs(a.getX() - b.getX()) <= EPSILON && Math.abs(a.getY() - b.getY()) <= EPSILON;
    }

    public static double signedArea(List<_IndexedVertex> vertices) {
        double area = 0.0;
        for (int i = 0; i < vertices.size(); i++) {
            _IndexedVertex current = vertices.get(i);
            _IndexedVertex next = vertices.get((i + 1) % vertices.size());
            area += current.getX() * next.getY() - next.getX() * current.getY();
        }
        return area * 0.5;
    }

    public static List<_IndexedVertex> removeConsecutiveDuplicates(List<_IndexedVertex> polygon) {
        ArrayList<_IndexedVertex> result = new ArrayList<>();
        for (_IndexedVertex vertex : polygon) {
            if (result.isEmpty() || !samePoint(result.get(result.size() - 1), vertex)) {
                result.add(vertex);
            }
        }
        if (result.size() > 1 && samePoint(result.get(0), result.get(result.size() - 1))) {
            result.remove(result.size() - 1);
        }
        return result;
    }
}
