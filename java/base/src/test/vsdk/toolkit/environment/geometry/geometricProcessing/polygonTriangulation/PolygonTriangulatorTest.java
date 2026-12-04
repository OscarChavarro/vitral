package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation;

import java.util.ArrayList;
import java.util.List;
import java.util.TreeSet;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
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

    private static final int MINIMUM_NUMBER_OF_EXAMPLES = 86;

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
                double direction = Math.atan2(vector.y, vector.x);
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
                PolygonMeasurer.contains(polygon, (a.x + b.x + c.x) / 3.0, (a.y + b.y + c.y) / 3.0));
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
        for ( int i = 0; i < polygon.loops.size(); ++i ) {
            List<Vertex2D> loop = polygon.loops.get(i).vertices;
            for ( int j = 0; j < loop.size(); ++j ) {
                if ( index >= triangulation.getVertexCount() ||
                     !triangulation.getVertex(index).equals(new Vector2Dd(loop.get(j).x, loop.get(j).y)) ) {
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
        return Math.toDegrees(Math.atan2(Math.abs(u.x * v.y - u.y * v.x), u.x * v.x + u.y * v.y));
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
                sumOfSquaredEdges += edge.x * edge.x + edge.y * edge.y;
            }
            sum += 4.0 * Math.sqrt(3.0) * triangulation.computeSignedArea(triangle) / sumOfSquaredEdges;
        }
        return sum / triangulation.getTriangleCount();
    }

    private static void checkRefinement(Polygon2D polygon, PolygonTriangulation triangulation, String name)
    {
        double triangleArea = PolygonMeasurer.area(polygon) / RefinedTriangulator.DEFAULT_TRIANGLE_COUNT;
        double desiredEdgeLength = Math.sqrt(4.0 * triangleArea / Math.sqrt(3.0));
        EdgeSet edges = new EdgeSet(triangulation);
        double longestEdge = 0.0;
        for ( int i = 0; i < edges.size(); ++i ) {
            Vector2Dd start = triangulation.getVertex(edges.get(i).start);
            Vector2Dd end = triangulation.getVertex(edges.get(i).end);
            longestEdge = Math.max(longestEdge, end.subtract(start).length());
        }
        expectLe(longestEdge, REFINED_MAXIMUM_EDGE * desiredEdgeLength * (1.0 + 1e-9),
            name + ": there is an edge longer than requested");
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
}
