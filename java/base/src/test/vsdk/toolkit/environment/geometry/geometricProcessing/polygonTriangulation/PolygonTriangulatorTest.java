package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;
import java.util.TreeSet;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.centroidalVoronoi.OptimizedTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.conforming.ConformingTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunay.DelaunayTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement.RefinedTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.gabriel.GabrielTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.earClipping.EarClippingTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition.MonotoneDecompositionTriangulator;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulatorTest.cpp`;
each test method has the name of its cpp test.
*/
class PolygonTriangulatorTest
{
    private static void addSquare(Polygon2D polygon, double minimum, double maximum, boolean isClockwise)
    {
        polygon.addVertex(minimum, minimum);
        if ( isClockwise ) {
            polygon.addVertex(minimum, maximum);
            polygon.addVertex(maximum, maximum);
            polygon.addVertex(maximum, minimum);
        }
        else {
            polygon.addVertex(maximum, minimum);
            polygon.addVertex(maximum, maximum);
            polygon.addVertex(minimum, maximum);
        }
    }

    private static void checkSquareWithHole(PolygonTriangulator triangulator,
        boolean isOuterClockwise, boolean isHoleClockwise)
    {
        Polygon2D polygon = new Polygon2D();
        addSquare(polygon, 0.0, 4.0, isOuterClockwise);
        polygon.nextLoop();
        addSquare(polygon, 1.0, 3.0, isHoleClockwise);

        PolygonTriangulation triangulation = triangulator.triangulate(polygon);

        expectEq(8, triangulation.getInputVertexCount());
        expectEq(8, triangulation.getVertexCount());
        expectEq(8, triangulation.getTriangleCount());
        expectTrue(triangulation.getVertex(4).equals(new Vector2Dd(1.0, 1.0)));
        double area = 0.0;
        for ( int i = 0; i < triangulation.getTriangleCount(); ++i ) {
            expectGt(triangulation.computeSignedArea(i), 0.0);
            area += triangulation.computeSignedArea(i);
        }
        expectNear(12.0, area, 1e-12);
    }

    private static final double AREA_TOLERANCE = 1e-9;

    // Guarantees of the refinement: see RefinedTriangulator.
    private static final double REFINED_MINIMUM_ANGLE = 20.7;

    private static final double REFINED_SAFE_INPUT_ANGLE = 60.0;

    private static final double REFINED_MAXIMUM_EDGE = 1.4;

    // Lowest mean regularity accepted in the optimized triangulations.
    private static final double OPTIMIZED_MINIMUM_REGULARITY = 0.7;

    private static final int MINIMUM_NUMBER_OF_EXAMPLES = 99;

    // Examples with constraints, from the example 87 on.
    private static final int MINIMUM_NUMBER_OF_CONSTRAINT_EXAMPLES = 13;

    // Distance, relative to the size of the polygon, under which a point is on a segment.
    private static final double ON_SEGMENT_TOLERANCE = 1e-11;

    private static class TriangulationEdge implements Comparable<TriangulationEdge>
    {
        final int start;
        final int end;

        TriangulationEdge(int start, int end)
        {
            this.start = start;
            this.end = end;
        }

        @Override
        public int compareTo(TriangulationEdge other)
        {
            return start != other.start ? start - other.start : end - other.end;
        }
    }

    /**
    Edges of the triangles, in counterclockwise order.
    */
    private static class EdgeSet
    {
        private final TreeSet<TriangulationEdge> edges;
        private final ArrayList<TriangulationEdge> list;
        private boolean hasDuplicates;

        EdgeSet(PolygonTriangulation triangulation)
        {
            edges = new TreeSet<>();
            list = new ArrayList<>();
            hasDuplicates = false;
            for ( int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle ) {
                for ( int i = 0; i < 3; ++i ) {
                    TriangulationEdge edge = new TriangulationEdge(
                        triangulation.getTriangleVertexIndex(triangle, i),
                        triangulation.getTriangleVertexIndex(triangle, (i + 1) % 3));
                    if ( edges.add(edge) ) {
                        list.add(edge);
                    }
                    else {
                        hasDuplicates = true;
                    }
                }
            }
        }

        /**
        An edge is repeated only when there are overlapping triangles.
        */
        boolean hasRepeatedEdges()
        {
            return hasDuplicates;
        }

        int size()
        {
            return list.size();
        }

        TriangulationEdge get(int i)
        {
            return list.get(i);
        }

        boolean isBoundary(TriangulationEdge edge)
        {
            return !edges.contains(new TriangulationEdge(edge.end, edge.start));
        }
    }

    private interface TriangulationCheck
    {
        void check(Polygon2D polygon, PolygonTriangulation triangulation, String name);
    }

    /**
    Smallest angle, in degrees, between boundary edges that share a vertex.
    */
    private static double smallestBoundaryAngle(PolygonTriangulation triangulation, EdgeSet edges)
    {
        double pi = Math.PI;
        ArrayList<ArrayList<Double>> directions = new ArrayList<>();
        for ( int i = 0; i < triangulation.getVertexCount(); ++i ) {
            directions.add(new ArrayList<>());
        }
        for ( int i = 0; i < edges.size(); ++i ) {
            TriangulationEdge edge = edges.get(i);
            if ( edges.isBoundary(edge) ) {
                Vector2Dd vector = triangulation.getVertex(edge.end).subtract(
                    triangulation.getVertex(edge.start));
                double direction = Math.atan2(vector.y(), vector.x());
                directions.get(edge.start).add(direction);
                directions.get(edge.end).add(direction > 0.0 ? direction - pi : direction + pi);
            }
        }

        double smallest = 2.0 * pi;
        for ( int i = 0; i < directions.size(); ++i ) {
            ArrayList<Double> angles = directions.get(i);
            angles.sort(null);
            for ( int j = 0; j < angles.size(); ++j ) {
                double next = j + 1 < angles.size() ? angles.get(j + 1) : angles.get(0) + 2.0 * pi;
                smallest = Math.min(smallest, next - angles.get(j));
            }
        }
        return Math.toDegrees(smallest);
    }

    private static void checkCoverage(Polygon2D polygon, PolygonTriangulation triangulation,
        EdgeSet edges, String name)
    {
        BoundingBox2D box = PolygonMeasurer.boundingBox(polygon);
        double tolerance = AREA_TOLERANCE * box.width() * box.height();
        double expectedArea = PolygonMeasurer.area(polygon);
        double totalArea = 0.0;
        boolean areCounterclockwise = true;
        boolean areInside = true;
        for ( int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle ) {
            double area = triangulation.computeSignedArea(triangle);
            Vector2Dd a = triangulation.getTriangleVertex(triangle, 0);
            Vector2Dd b = triangulation.getTriangleVertex(triangle, 1);
            Vector2Dd c = triangulation.getTriangleVertex(triangle, 2);
            totalArea += area;
            areCounterclockwise = areCounterclockwise && area > 0.0;
            // The centroid of a sliver may be rounded to the other side of an edge.
            areInside = areInside && (area < tolerance ||
                PolygonMeasurer.contains(polygon, (a.x() + b.x() + c.x()) / 3.0, (a.y() + b.y() + c.y()) / 3.0));
        }
        expectNear(expectedArea, totalArea, tolerance, name + ": the triangles do not cover the polygon area");
        expectTrue(areCounterclockwise, name + ": there is a degenerate or inverted triangle");
        expectTrue(areInside, name + ": there is a triangle outside of the polygon");
        expectTrue(expectedArea <= tolerance || triangulation.getTriangleCount() > 0,
            name + ": there are no triangles");
        expectFalse(edges.hasRepeatedEdges(), name + ": there are overlapping triangles");
    }

    private static boolean preservesInputVertices(Polygon2D polygon, PolygonTriangulation triangulation)
    {
        int index = 0;
        for ( int i = 0; i < polygon.getLoops().size(); ++i ) {
            List<Vertex2D> loop = polygon.getLoops().get(i).getVertices();
            for ( int j = 0; j < loop.size(); ++j ) {
                if ( index >= triangulation.getVertexCount() ||
                     !triangulation.getVertex(index).equals(new Vector2Dd(loop.get(j).getX(), loop.get(j).getY())) ) {
                    return false;
                }
                ++index;
            }
        }
        return index == triangulation.getInputVertexCount();
    }

    private static void checkTriangulation(Polygon2D polygon, PolygonTriangulation triangulation, String name)
    {
        expectTrue(preservesInputVertices(polygon, triangulation),
            name + ": the input vertices are not preserved");
        checkCoverage(polygon, triangulation, new EdgeSet(triangulation), name);
    }

    /**
    Angle at `a`, in degrees.
    */
    private static double angleAt(Vector2Dd a, Vector2Dd b, Vector2Dd c)
    {
        Vector2Dd u = b.subtract(a);
        Vector2Dd v = c.subtract(a);
        return Math.toDegrees(Math.atan2(Math.abs(u.x() * v.y() - u.y() * v.x()), u.x() * v.x() + u.y() * v.y()));
    }

    private static double smallestAngle(PolygonTriangulation triangulation)
    {
        double smallest = 180.0;
        for ( int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle ) {
            for ( int i = 0; i < 3; ++i ) {
                smallest = Math.min(smallest, angleAt(
                    triangulation.getTriangleVertex(triangle, i),
                    triangulation.getTriangleVertex(triangle, (i + 1) % 3),
                    triangulation.getTriangleVertex(triangle, (i + 2) % 3)));
            }
        }
        return smallest;
    }

    /**
    The regularity of a triangle, 4 sqrt(3) area / (sum of squared edges), is 1 if it is equilateral,
    and 0 if it is degenerate.
    */
    private static double meanRegularity(PolygonTriangulation triangulation)
    {
        double sum = 0.0;
        for ( int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle ) {
            double sumOfSquaredEdges = 0.0;
            for ( int i = 0; i < 3; ++i ) {
                Vector2Dd edge = triangulation.getTriangleVertex(triangle, (i + 1) % 3).subtract(
                    triangulation.getTriangleVertex(triangle, i));
                sumOfSquaredEdges += edge.x() * edge.x() + edge.y() * edge.y();
            }
            sum += 4.0 * Math.sqrt(3.0) * triangulation.computeSignedArea(triangle) / sumOfSquaredEdges;
        }
        return sum / triangulation.getTriangleCount();
    }

    private static void checkLongestEdge(Polygon2D polygon, PolygonTriangulation triangulation,
        EdgeSet edges, String name)
    {
        double triangleArea = PolygonMeasurer.area(polygon) / RefinedTriangulator.DEFAULT_TRIANGLE_COUNT;
        double desiredEdgeLength = Math.sqrt(4.0 * triangleArea / Math.sqrt(3.0));
        double longestEdge = 0.0;
        for ( int i = 0; i < edges.size(); ++i ) {
            Vector2Dd start = triangulation.getVertex(edges.get(i).start);
            Vector2Dd end = triangulation.getVertex(edges.get(i).end);
            longestEdge = Math.max(longestEdge, end.subtract(start).length());
        }
        expectLe(longestEdge, REFINED_MAXIMUM_EDGE * desiredEdgeLength * (1.0 + 1e-9),
            name + ": there is an edge longer than requested");
    }

    private static void checkRefinement(Polygon2D polygon, PolygonTriangulation triangulation, String name)
    {
        EdgeSet edges = new EdgeSet(triangulation);
        checkLongestEdge(polygon, triangulation, edges, name);
        if ( smallestBoundaryAngle(triangulation, edges) >= REFINED_SAFE_INPUT_ANGLE ) {
            expectGe(smallestAngle(triangulation), REFINED_MINIMUM_ANGLE,
                name + ": there is an angle below the guaranteed minimum");
        }
    }

    /**
    Contour that crosses itself many times.
    */
    private static void addCrossings(Polygon2D polygon)
    {
        double[][] vertices = {
            {16.0, 13.0}, {7.0, 6.0}, {20.0, 16.0}, {1.0, 20.0}, {6.0, 19.0},
            {7.0, 15.0}, {6.0, 19.0}, {1.0, 1.0}, {14.0, 7.0}
        };
        for ( double[] vertex : vertices ) {
            polygon.addVertex(vertex[0], vertex[1]);
        }
    }

    /**
    `check` is null if the algorithm does not have guarantees of its own.
    */
    private static void checkExamples(PolygonTriangulator triangulator,
        ArrayList<String> exclusions, TriangulationCheck check)
    {
        ArrayList<String> names = PolygonTestFiles.names();
        expectGe(names.size(), MINIMUM_NUMBER_OF_EXAMPLES);
        for ( int i = 0; i < names.size(); ++i ) {
            if ( exclusions.contains(names.get(i)) ) {
                continue;
            }
            Polygon2D polygon = new Polygon2D();
            expectTrue(PolygonTestFiles.read(names.get(i), polygon), names.get(i));
            PolygonTriangulation triangulation = triangulator.triangulate(polygon);
            checkTriangulation(polygon, triangulation, names.get(i));
            if ( check != null && triangulation.getTriangleCount() > 0 ) {
                check.check(polygon, triangulation, names.get(i));
            }
        }
    }

    /**
    For the algorithms that support any polygon.
    */
    private static void checkAllPolygons(PolygonTriangulator triangulator, TriangulationCheck check)
    {
        checkExamples(triangulator, new ArrayList<>(), check);

        Polygon2D polygon = new Polygon2D();
        addCrossings(polygon);
        PolygonTriangulation triangulation = triangulator.triangulate(polygon);
        expectGt(triangulation.getTriangleCount(), 0, "crossings");
        checkTriangulation(polygon, triangulation, "crossings");
        if ( check != null ) {
            check.check(polygon, triangulation, "crossings");
        }
    }

    @Test
    void monotoneDecompositionCoversSquareWithHole()
    {
        // Action / Assert
        checkSquareWithHole(new MonotoneDecompositionTriangulator(), false, true);
        checkSquareWithHole(new MonotoneDecompositionTriangulator(), false, false);
        checkSquareWithHole(new MonotoneDecompositionTriangulator(), true, true);
        checkSquareWithHole(new MonotoneDecompositionTriangulator(), true, false);
    }

    @Test
    void earClippingCoversSquareWithHole()
    {
        // Action / Assert
        checkSquareWithHole(new EarClippingTriangulator(), false, true);
        checkSquareWithHole(new EarClippingTriangulator(), false, false);
        checkSquareWithHole(new EarClippingTriangulator(), true, true);
        checkSquareWithHole(new EarClippingTriangulator(), true, false);
    }

    @Test
    void monotoneDecompositionOfEmptyPolygonHasNoTriangles()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();

        // Action
        PolygonTriangulation triangulation = new MonotoneDecompositionTriangulator().triangulate(polygon);

        // Assert
        expectEq(0, triangulation.getVertexCount());
        expectEq(0, triangulation.getTriangleCount());
    }

    @Test
    void addedVerticesFollowTheOnesOfThePolygon()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();
        addSquare(polygon, 0.0, 2.0, false);

        // Action
        PolygonTriangulation triangulation = new PolygonTriangulation(polygon);

        // Assert
        expectEq(0, triangulation.getTriangleCount());

        // Action
        int vertexIndex = triangulation.addVertex(new Vector2Dd(1.0, 1.0));
        triangulation.addTriangle(0, 1, 4);
        double signedArea = triangulation.computeSignedArea(0);

        // Assert
        expectEq(4, vertexIndex);
        expectEq(4, triangulation.getInputVertexCount());
        expectEq(5, triangulation.getVertexCount());
        expectEq(4, triangulation.getTriangleVertexIndex(0, 2));
        expectDoubleEq(1.0, signedArea);
    }

    @Test
    void monotoneDecomposition()
    {
        // Action
        ArrayList<String> exclusions = PolygonTestFiles.monotoneExclusions();

        // Assert
        expectGt(exclusions.size(), 0);

        // Action / Assert
        checkExamples(new MonotoneDecompositionTriangulator(), exclusions,
            (polygon, triangulation, name) ->
                expectEq(triangulation.getInputVertexCount(), triangulation.getVertexCount(),
                    name + ": there are added vertices"));
    }

    @Test
    void earClipping()
    {
        // Action / Assert
        checkExamples(new EarClippingTriangulator(), PolygonTestFiles.monotoneExclusions(),
            (polygon, triangulation, name) ->
                expectEq(triangulation.getInputVertexCount(), triangulation.getVertexCount(),
                    name + ": there are added vertices"));
    }

    @Test
    void earClippingOfEmptyPolygonHasNoTriangles()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();

        // Action
        PolygonTriangulation triangulation = new EarClippingTriangulator().triangulate(polygon);

        // Assert
        expectEq(0, triangulation.getVertexCount());
        expectEq(0, triangulation.getTriangleCount());
    }

    @Test
    void delaunay()
    {
        // Action / Assert
        checkAllPolygons(new DelaunayTriangulator(), null);
    }

    @Test
    void conforming()
    {
        // Action / Assert
        checkAllPolygons(new ConformingTriangulator(), null);
    }

    @Test
    void gabriel()
    {
        // Action / Assert
        checkAllPolygons(new GabrielTriangulator(), null);
    }

    @Test
    void delaunayRefinement()
    {
        // Action / Assert
        checkAllPolygons(new RefinedTriangulator(), PolygonTriangulatorTest::checkRefinement);
    }

    @Test
    void centroidalVoronoi()
    {
        // Action / Assert
        checkAllPolygons(new OptimizedTriangulator(),
            (polygon, triangulation, name) ->
                expectGe(meanRegularity(triangulation), OPTIMIZED_MINIMUM_REGULARITY,
                    name + ": the triangles are not regular enough"));
    }

    /**
    Signed area of the parallelogram of a, b and c.
    */
    private static double cross(Vector2Dd a, Vector2Dd b, Vector2Dd c)
    {
        return (b.x() - a.x()) * (c.y() - a.y()) - (b.y() - a.y()) * (c.x() - a.x());
    }

    private static boolean isOnSegment(Vector2Dd point, Vector2Dd start, Vector2Dd end, double tolerance)
    {
        Vector2Dd direction = end.subtract(start);
        double length = direction.length();
        if ( length == 0.0 ) {
            return point.subtract(start).length() <= tolerance;
        }
        Vector2Dd offset = point.subtract(start);
        double along = (offset.x() * direction.x() + offset.y() * direction.y()) / length;
        return Math.abs(cross(start, end, point)) / length <= tolerance &&
            along >= -tolerance && along <= length + tolerance;
    }

    private static boolean isOnBoundary(Polygon2D polygon, Vector2Dd point, double tolerance)
    {
        for ( int i = 0; i < polygon.getLoops().size(); ++i ) {
            List<Vertex2D> loop = polygon.getLoops().get(i).getVertices();
            for ( int j = 0; j < loop.size(); ++j ) {
                Vertex2D a = loop.get(j);
                Vertex2D b = loop.get((j + 1) % loop.size());
                if ( isOnSegment(point, new Vector2Dd(a.getX(), a.getY()), new Vector2Dd(b.getX(), b.getY()), tolerance) ) {
                    return true;
                }
            }
        }
        return false;
    }

    private static boolean isInClosedDomain(Polygon2D polygon, Vector2Dd point, double tolerance)
    {
        return PolygonMeasurer.contains(polygon, point.x(), point.y()) || isOnBoundary(polygon, point, tolerance);
    }

    /**
    Length of the parts of the segment in the polygon or on its boundary: the segment is cut where
    it crosses the edges of the polygon, and the middle of each part is tested.
    */
    private static double lengthInDomain(Polygon2D polygon, Vector2Dd start, Vector2Dd end, double tolerance)
    {
        ArrayList<Double> cuts = new ArrayList<>();
        cuts.add(0.0);
        cuts.add(1.0);
        for ( int i = 0; i < polygon.getLoops().size(); ++i ) {
            List<Vertex2D> loop = polygon.getLoops().get(i).getVertices();
            for ( int j = 0; j < loop.size(); ++j ) {
                Vector2Dd a = new Vector2Dd(loop.get(j).getX(), loop.get(j).getY());
                Vector2Dd b = new Vector2Dd(loop.get((j + 1) % loop.size()).getX(), loop.get((j + 1) % loop.size()).getY());
                double denominator = cross(new Vector2Dd(), end.subtract(start), b.subtract(a));
                if ( denominator != 0.0 ) {
                    double t = cross(new Vector2Dd(), a.subtract(start), b.subtract(a)) / denominator;
                    if ( t > 0.0 && t < 1.0 ) {
                        cuts.add(t);
                    }
                }
            }
        }
        cuts.sort(null);
        double length = end.subtract(start).length();
        double inside = 0.0;
        for ( int i = 0; i + 1 < cuts.size(); ++i ) {
            double middle = (cuts.get(i) + cuts.get(i + 1)) / 2.0;
            Vector2Dd point = new Vector2Dd(start.x() + middle * (end.x() - start.x()), start.y() + middle * (end.y() - start.y()));
            if ( isInClosedDomain(polygon, point, tolerance) ) {
                inside += (cuts.get(i + 1) - cuts.get(i)) * length;
            }
        }
        return inside;
    }

    /**
    Whether the interiors of the segments cross at one point, clearly.
    */
    private static boolean doCross(Vector2Dd a, Vector2Dd b, Vector2Dd p, Vector2Dd q, double tolerance)
    {
        double abLength = b.subtract(a).length();
        double pqLength = q.subtract(p).length();
        double ap = cross(a, b, p) / abLength;
        double aq = cross(a, b, q) / abLength;
        double pa = cross(p, q, a) / pqLength;
        double pb = cross(p, q, b) / pqLength;
        return ((ap > tolerance && aq < -tolerance) || (ap < -tolerance && aq > tolerance)) &&
            ((pa > tolerance && pb < -tolerance) || (pa < -tolerance && pb > tolerance));
    }

    private static void checkConstraintVertex(Polygon2D polygon, PolygonTriangulation triangulation,
        Vector2Dd position, int vertex, double tolerance, String name)
    {
        if ( isInClosedDomain(polygon, position, tolerance) ) {
            expectGe(vertex, 0, name + ": a constraint vertex in the polygon has no index");
            Vector2Dd result = triangulation.getVertex(vertex);
            expectTrue(result.x() == position.x() && result.y() == position.y(), name + ": a constraint vertex has moved");
            boolean isUsed = false;
            for ( int triangle = 0; triangle < triangulation.getTriangleCount() && !isUsed; ++triangle ) {
                for ( int corner = 0; corner < 3; ++corner ) {
                    isUsed = isUsed || triangulation.getTriangleVertexIndex(triangle, corner) == vertex;
                }
            }
            expectTrue(isUsed, name + ": a constraint vertex is not a vertex of the triangles");
        }
        else if ( !isOnBoundary(polygon, position, 1e3 * tolerance) ) {
            expectEq(-1, vertex, name + ": a constraint vertex outside of the polygon has an index");
        }
    }

    private static void checkConstraints(Polygon2D polygon, TriangulationConstraints constraints,
        PolygonTriangulation triangulation, String name)
    {
        BoundingBox2D box = PolygonMeasurer.boundingBox(polygon);
        double tolerance = ON_SEGMENT_TOLERANCE * Math.max(box.width(), box.height());

        for ( int i = 0; i < constraints.getPointCount(); ++i ) {
            checkConstraintVertex(polygon, triangulation, constraints.getPoint(i),
                triangulation.getPointVertexIndex(i), tolerance, name);
        }
        for ( int i = 0; i < constraints.getSegmentCount(); ++i ) {
            for ( int end = 0; end < 2; ++end ) {
                checkConstraintVertex(polygon, triangulation, constraints.getSegmentVertex(i, end),
                    triangulation.getSegmentVertexIndex(i, end), tolerance, name);
            }
        }

        // Each edge, once, with the segment that it reports
        TreeMap<TriangulationEdge, Integer> edges = new TreeMap<>();
        for ( int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle ) {
            for ( int corner = 0; corner < 3; ++corner ) {
                int a = triangulation.getTriangleVertexIndex(triangle, corner);
                int b = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
                int segment = triangulation.getTriangleEdgeSegment(triangle, corner);
                edges.put(new TriangulationEdge(Math.min(a, b), Math.max(a, b)), segment);
                if ( segment >= 0 ) {
                    expectTrue(isOnSegment(triangulation.getVertex(a), constraints.getSegmentStart(segment),
                        constraints.getSegmentEnd(segment), tolerance) &&
                        isOnSegment(triangulation.getVertex(b), constraints.getSegmentStart(segment),
                        constraints.getSegmentEnd(segment), tolerance),
                        name + ": an edge is not on the segment that it reports");
                }
            }
        }

        for ( int i = 0; i < constraints.getSegmentCount(); ++i ) {
            Vector2Dd start = constraints.getSegmentStart(i);
            Vector2Dd end = constraints.getSegmentEnd(i);
            double covered = 0.0;
            for ( Map.Entry<TriangulationEdge, Integer> entry : edges.entrySet() ) {
                TriangulationEdge edge = entry.getKey();
                Vector2Dd a = triangulation.getVertex(edge.start);
                Vector2Dd b = triangulation.getVertex(edge.end);
                int segment = entry.getValue();
                if ( segment >= 0 && isOnSegment(a, start, end, tolerance) &&
                     isOnSegment(b, start, end, tolerance) ) {
                    covered += b.subtract(a).length();
                }
            }
            expectNear(lengthInDomain(polygon, start, end, tolerance), covered, 1e3 * tolerance,
                name + ": segment " + i + " is not covered by constrained edges");

            if ( start.x() == end.x() && start.y() == end.y() ) {
                continue;
            }
            for ( int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle ) {
                for ( int corner = 0; corner < 3; ++corner ) {
                    expectFalse(doCross(triangulation.getTriangleVertex(triangle, corner),
                        triangulation.getTriangleVertex(triangle, (corner + 1) % 3), start, end, tolerance),
                        name + ": triangle " + triangle + " crosses segment " + i);
                }
            }
        }
    }

    /**
    The circle of each triangle does not have inside the opposite vertex of a neighbor, unless
    the edge between them is on the boundary or on a constraint.
    */
    private static void checkLocallyDelaunay(Polygon2D polygon, TriangulationConstraints constraints,
        PolygonTriangulation triangulation, String name)
    {
        TreeMap<TriangulationEdge, Integer> opposite = new TreeMap<>();
        for ( int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle ) {
            for ( int corner = 0; corner < 3; ++corner ) {
                opposite.put(new TriangulationEdge(triangulation.getTriangleVertexIndex(triangle, corner),
                    triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3)),
                    triangulation.getTriangleVertexIndex(triangle, (corner + 2) % 3));
            }
        }
        for ( int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle ) {
            for ( int corner = 0; corner < 3; ++corner ) {
                if ( triangulation.isTriangleEdgeOnBoundary(triangle, corner) ||
                     triangulation.getTriangleEdgeSegment(triangle, corner) >= 0 ) {
                    continue;
                }
                int a = triangulation.getTriangleVertexIndex(triangle, corner);
                int b = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
                Vector2Dd pa = triangulation.getVertex(a);
                Vector2Dd pb = triangulation.getVertex(b);
                Vector2Dd pc = triangulation.getVertex(triangulation.getTriangleVertexIndex(triangle, (corner + 2) % 3));
                Vector2Dd pd = triangulation.getVertex(opposite.get(new TriangulationEdge(b, a)));
                // In-circle determinant, relative to the size of the triangles
                double adx = pa.x() - pd.x();
                double ady = pa.y() - pd.y();
                double bdx = pb.x() - pd.x();
                double bdy = pb.y() - pd.y();
                double cdx = pc.x() - pd.x();
                double cdy = pc.y() - pd.y();
                double determinant = (adx * adx + ady * ady) * (bdx * cdy - cdx * bdy) -
                    (bdx * bdx + bdy * bdy) * (adx * cdy - cdx * ady) +
                    (cdx * cdx + cdy * cdy) * (adx * bdy - bdx * ady);
                double scale = Math.max(adx * adx + ady * ady,
                    Math.max(bdx * bdx + bdy * bdy, cdx * cdx + cdy * cdy));
                expectLe(determinant, 1e-9 * scale * scale,
                    name + ": edge of triangle " + triangle + " is not locally Delaunay");
            }
        }
    }

    /**
    Smallest angle, in degrees, between edges on the boundary or on a constraint that share a vertex.
    */
    private static double smallestInputAngle(PolygonTriangulation triangulation)
    {
        double pi = Math.PI;
        ArrayList<ArrayList<Double>> directions = new ArrayList<>();
        for ( int i = 0; i < triangulation.getVertexCount(); ++i ) {
            directions.add(new ArrayList<>());
        }
        TreeSet<TriangulationEdge> edges = new TreeSet<>();
        for ( int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle ) {
            for ( int corner = 0; corner < 3; ++corner ) {
                int a = triangulation.getTriangleVertexIndex(triangle, corner);
                int b = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
                if ( (triangulation.isTriangleEdgeOnBoundary(triangle, corner) ||
                      triangulation.getTriangleEdgeSegment(triangle, corner) >= 0) &&
                     edges.add(new TriangulationEdge(Math.min(a, b), Math.max(a, b))) ) {
                    Vector2Dd vector = triangulation.getVertex(b).subtract(triangulation.getVertex(a));
                    double direction = Math.atan2(vector.y(), vector.x());
                    directions.get(a).add(direction);
                    directions.get(b).add(direction > 0.0 ? direction - pi : direction + pi);
                }
            }
        }
        double smallest = 2.0 * pi;
        for ( int i = 0; i < directions.size(); ++i ) {
            ArrayList<Double> angles = directions.get(i);
            angles.sort(null);
            for ( int j = 0; j < angles.size(); ++j ) {
                double next = j + 1 < angles.size() ? angles.get(j + 1) : angles.get(0) + 2.0 * pi;
                smallest = Math.min(smallest, next - angles.get(j));
            }
        }
        return Math.toDegrees(smallest);
    }

    /**
    The guarantees of the refinement, with the constraints as part of the input.
    */
    private static void checkConstrainedRefinement(Polygon2D polygon, TriangulationConstraints constraints,
        PolygonTriangulation triangulation, String name)
    {
        checkLongestEdge(polygon, triangulation, new EdgeSet(triangulation), name);
        if ( smallestInputAngle(triangulation) >= REFINED_SAFE_INPUT_ANGLE ) {
            expectGe(smallestAngle(triangulation), REFINED_MINIMUM_ANGLE,
                name + ": there is an angle below the guaranteed minimum");
        }
    }

    /**
    The constraint points are vertices of the result at their positions, that checkConstraints
    verifies: there is nothing else that may have moved.
    */
    private interface ConstrainedTriangulationCheck
    {
        void check(Polygon2D polygon, TriangulationConstraints constraints, PolygonTriangulation triangulation,
            String name);
    }

    /**
    `check` is null if the algorithm does not have guarantees of its own.
    */
    private static void checkConstraintExamples(PolygonTriangulator triangulator, String method,
        ConstrainedTriangulationCheck check)
    {
        ArrayList<String> names = PolygonTestFiles.names();
        ArrayList<String> exclusions = PolygonTestFiles.constraintExclusions(method);
        int constrained = 0;
        for ( int i = 0; i < names.size(); ++i ) {
            Polygon2D polygon = new Polygon2D();
            TriangulationConstraints constraints = new TriangulationConstraints();
            expectTrue(PolygonTestFiles.read(names.get(i), polygon, constraints), names.get(i));
            if ( constraints.isEmpty() ) {
                continue;
            }
            ++constrained;
            if ( exclusions.contains(names.get(i)) ) {
                continue;
            }
            PolygonTriangulation triangulation = triangulator.triangulate(polygon, constraints);
            checkCoverage(polygon, triangulation, new EdgeSet(triangulation), names.get(i));
            checkConstraints(polygon, constraints, triangulation, names.get(i));
            if ( check != null ) {
                check.check(polygon, constraints, triangulation, names.get(i));
            }
        }
        expectGe(constrained, MINIMUM_NUMBER_OF_CONSTRAINT_EXAMPLES);
    }

    /**
    Without constraints, both entry points give the same vertices and triangles.
    */
    private static void checkEmptyConstraints(PolygonTriangulator triangulator, ArrayList<String> exclusions)
    {
        ArrayList<String> names = PolygonTestFiles.names();
        for ( int i = 0; i < names.size(); ++i ) {
            if ( exclusions.contains(names.get(i)) ) {
                continue;
            }
            String name = names.get(i);
            Polygon2D polygon = new Polygon2D();
            expectTrue(PolygonTestFiles.read(name, polygon), name);
            PolygonTriangulation expected = triangulator.triangulate(polygon);
            PolygonTriangulation result = triangulator.triangulate(polygon, new TriangulationConstraints());
            expectEq(expected.getVertexCount(), result.getVertexCount(), name);
            expectEq(expected.getTriangleCount(), result.getTriangleCount(), name);
            for ( int j = 0; j < expected.getVertexCount(); ++j ) {
                Vector2Dd a = expected.getVertex(j);
                Vector2Dd b = result.getVertex(j);
                expectTrue(a.x() == b.x() && a.y() == b.y(), name);
            }
            for ( int j = 0; j < expected.getTriangleCount(); ++j ) {
                for ( int corner = 0; corner < 3; ++corner ) {
                    expectEq(expected.getTriangleVertexIndex(j, corner), result.getTriangleVertexIndex(j, corner),
                        name);
                }
            }
        }
    }

    @Test
    void constraintVerticesFollowTheOnesOfThePolygon()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();
        addSquare(polygon, 0.0, 4.0, false);
        TriangulationConstraints constraints = new TriangulationConstraints();
        int crossing = constraints.addSegment(-1.0, 2.0, 5.0, 2.0);
        int inside = constraints.addSegment(1.0, 1.0, 0.0, 0.0);
        int point = constraints.addPoint(3.0, 3.0);
        int outside = constraints.addPoint(9.0, 9.0);

        // Action
        PolygonTriangulation triangulation = new DelaunayTriangulator().triangulate(polygon, constraints);

        // Assert
        expectEq(4, triangulation.getInputVertexCount());
        expectEq(2, triangulation.getConstraintVertexCount());
        expectEq(-1, triangulation.getSegmentVertexIndex(crossing, 0));
        expectEq(-1, triangulation.getSegmentVertexIndex(crossing, 1));
        expectEq(4, triangulation.getSegmentVertexIndex(inside, 0));
        expectEq(0, triangulation.getSegmentVertexIndex(inside, 1));
        expectEq(5, triangulation.getPointVertexIndex(point));
        expectEq(-1, triangulation.getPointVertexIndex(outside));
        expectEq(8, triangulation.getVertexCount());
    }

    @Test
    void monotoneDecompositionWithConstraints()
    {
        // Action / Assert
        checkConstraintExamples(new MonotoneDecompositionTriangulator(), "monotone", null);
        checkEmptyConstraints(new MonotoneDecompositionTriangulator(), PolygonTestFiles.monotoneExclusions());
    }

    @Test
    void earClippingWithConstraints()
    {
        // Action / Assert
        checkConstraintExamples(new EarClippingTriangulator(), "earclipping", null);
        checkEmptyConstraints(new EarClippingTriangulator(), PolygonTestFiles.monotoneExclusions());
    }

    @Test
    void delaunayWithConstraints()
    {
        // Action / Assert
        checkConstraintExamples(new DelaunayTriangulator(), "delaunay", PolygonTriangulatorTest::checkLocallyDelaunay);
        checkEmptyConstraints(new DelaunayTriangulator(), new ArrayList<>());
    }

    @Test
    void conformingWithConstraints()
    {
        // Action / Assert
        checkConstraintExamples(new ConformingTriangulator(), "conforming", null);
        checkEmptyConstraints(new ConformingTriangulator(), new ArrayList<>());
    }

    @Test
    void gabrielWithConstraints()
    {
        // Action / Assert
        checkConstraintExamples(new GabrielTriangulator(), "gabriel", null);
        checkEmptyConstraints(new GabrielTriangulator(), new ArrayList<>());
    }

    @Test
    void delaunayRefinementWithConstraints()
    {
        // Action / Assert
        checkConstraintExamples(new RefinedTriangulator(), "refined",
            PolygonTriangulatorTest::checkConstrainedRefinement);
        checkEmptyConstraints(new RefinedTriangulator(), new ArrayList<>());
    }

    @Test
    void centroidalVoronoiWithConstraints()
    {
        // Action / Assert
        checkConstraintExamples(new OptimizedTriangulator(), "optimized", null);
        checkEmptyConstraints(new OptimizedTriangulator(), new ArrayList<>());
    }
}
