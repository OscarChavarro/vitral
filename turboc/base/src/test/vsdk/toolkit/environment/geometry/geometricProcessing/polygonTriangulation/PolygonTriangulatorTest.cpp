#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <math.h>

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/Comparator.h"
#include "java/util/Iterator.h"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonMeasurer.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTestFiles.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/OptimizedTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/conforming/ConformingTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/gabriel/GabrielTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"

// Triangulates the example polygons with every algorithm, and checks the results against properties
// of the polygons that are computed without triangulating.

/*
C++ port note: VitralTest.h has no messages for the expectations, so they are
comments here. The name of the example (SCOPED_TRACE in cpp) is printed after
its failures.
*/

static const double AREA_TOLERANCE = 1e-9;

// Guarantees of the refinement: see RefinedTriangulator.cpp.
static const double REFINED_MINIMUM_ANGLE = 20.7;

static const double REFINED_SAFE_INPUT_ANGLE = 60.0;

static const double REFINED_MAXIMUM_EDGE = 1.4;

// Lowest mean regularity accepted in the optimized triangulations.
static const double OPTIMIZED_MINIMUM_REGULARITY = 0.7;

static const long MINIMUM_NUMBER_OF_EXAMPLES = 99;

// Examples with constraints, from the example 87 on.
static const long MINIMUM_NUMBER_OF_CONSTRAINT_EXAMPLES = 13;

// Distance, relative to the size of the polygon, under which a point is on a segment.
static const double ON_SEGMENT_TOLERANCE = 1e-11;

class TriangulationEdge {
public:
    int start;
    int end;

    // Only used by ArrayList
    TriangulationEdge() : start(0), end(0) {}
    TriangulationEdge(int from, int to) : start(from), end(to) {}

    int compareTo(const TriangulationEdge& other) const
    {
        return start != other.start ? start - other.start : end - other.end;
    }
};

inline int
_naturalOrderValueLess(const TriangulationEdge& a, const TriangulationEdge& b)
{
    return a.compareTo(b) < 0;
}

// Edges of the triangles, in counterclockwise order.
class EdgeSet {
public:
    explicit EdgeSet(const PolygonTriangulation& triangulation)
        : hasDuplicates(FALSE)
    {
        for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            for (int i = 0; i < 3; ++i) {
                const TriangulationEdge edge(triangulation.getTriangleVertexIndex(triangle, i),
                    triangulation.getTriangleVertexIndex(triangle, (i + 1) % 3));
                if (edges.add(edge)) {
                    list.add(edge);
                }
                else {
                    hasDuplicates = TRUE;
                }
            }
        }
    }

    // An edge is repeated only when there are overlapping triangles.
    BOOLEAN hasRepeatedEdges() const { return hasDuplicates; }

    long size() const { return list.size(); }
    const TriangulationEdge& get(long i) const { return list.get(i); }

    BOOLEAN isBoundary(const TriangulationEdge& edge) const
    {
        return !edges.contains(TriangulationEdge(edge.end, edge.start));
    }

private:
    TreeSet<TriangulationEdge> edges;
    ArrayList<TriangulationEdge> list;
    BOOLEAN hasDuplicates;
};

// Smallest angle, in degrees, between boundary edges that share a vertex.
static double smallestBoundaryAngle(const PolygonTriangulation& triangulation, const EdgeSet& edges)
{
    const double pi = Math::PI;
    ArrayList<ArrayList<double> > directions;
    long i;
    for (i = 0; i < triangulation.getVertexCount(); ++i) {
        directions.add(ArrayList<double>());
    }
    for (i = 0; i < edges.size(); ++i) {
        const TriangulationEdge& edge = edges.get(i);
        if (edges.isBoundary(edge)) {
            const Vector2Dd vector = triangulation.getVertex(edge.end).subtract(
                triangulation.getVertex(edge.start));
            const double direction = atan2(vector.y(), vector.x());
            directions.get(edge.start).add(direction);
            directions.get(edge.end).add(direction > 0.0 ? direction - pi : direction + pi);
        }
    }

    double smallest = 2.0 * pi;
    for (i = 0; i < directions.size(); ++i) {
        ArrayList<double>& angles = directions.get(i);
        angles.sort(_NaturalOrderComparator<double>());
        for (long j = 0; j < angles.size(); ++j) {
            const double next = j + 1 < angles.size() ? angles.get(j + 1) : angles.get(0) + 2.0 * pi;
            smallest = Math::min(smallest, next - angles.get(j));
        }
    }
    return Math::toDegrees(smallest);
}

static void checkCoverage(const Polygon2D& polygon, const PolygonTriangulation& triangulation,
    const EdgeSet& edges)
{
    const BoundingBox2D box = PolygonMeasurer::boundingBox(polygon);
    const double tolerance = AREA_TOLERANCE * box.width() * box.height();
    const double expectedArea = PolygonMeasurer::area(polygon);
    double totalArea = 0.0;
    BOOLEAN areCounterclockwise = TRUE;
    BOOLEAN areInside = TRUE;
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        const double area = triangulation.computeSignedArea(triangle);
        const Vector2Dd& a = triangulation.getTriangleVertex(triangle, 0);
        const Vector2Dd& b = triangulation.getTriangleVertex(triangle, 1);
        const Vector2Dd& c = triangulation.getTriangleVertex(triangle, 2);
        totalArea += area;
        areCounterclockwise = areCounterclockwise && area > 0.0;
        // The centroid of a sliver may be rounded to the other side of an edge.
        areInside = areInside && (area < tolerance ||
            PolygonMeasurer::contains(polygon, (a.x() + b.x() + c.x()) / 3.0, (a.y() + b.y() + c.y()) / 3.0));
    }
    // the triangles do not cover the polygon area
    EXPECT_NEAR(expectedArea, totalArea, tolerance);
    // there is a degenerate or inverted triangle
    EXPECT_TRUE(areCounterclockwise);
    // there is a triangle outside of the polygon
    EXPECT_TRUE(areInside);
    // there are no triangles
    EXPECT_TRUE(expectedArea <= tolerance || triangulation.getTriangleCount() > 0);
    // there are overlapping triangles
    EXPECT_FALSE(edges.hasRepeatedEdges());
}

static BOOLEAN preservesInputVertices(const Polygon2D& polygon,
    const PolygonTriangulation& triangulation)
{
    long index = 0;
    for (long i = 0; i < polygon.getLoops().size(); ++i) {
        const ArrayList<Vertex2D>& loop = polygon.getLoops().get(i)->getVertices();
        for (long j = 0; j < loop.size(); ++j) {
            if (index >= triangulation.getVertexCount() ||
                !(triangulation.getVertex(index) == Vector2Dd(loop.get(j).getX(), loop.get(j).getY()))) {
                return FALSE;
            }
            ++index;
        }
    }
    return index == triangulation.getInputVertexCount();
}

static void checkTriangulation(const Polygon2D& polygon, const PolygonTriangulation& triangulation)
{
    // the input vertices are not preserved
    EXPECT_TRUE(preservesInputVertices(polygon, triangulation));
    checkCoverage(polygon, triangulation, EdgeSet(triangulation));
}

// Angle at `a`, in degrees.
static double angleAt(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& c)
{
    const Vector2Dd u = b.subtract(a);
    const Vector2Dd v = c.subtract(a);
    return Math::toDegrees(
        atan2(Math::abs(u.x() * v.y() - u.y() * v.x()), u.x() * v.x() + u.y() * v.y()));
}

static double smallestAngle(const PolygonTriangulation& triangulation)
{
    double smallest = 180.0;
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (int i = 0; i < 3; ++i) {
            smallest = Math::min(smallest, angleAt(
                triangulation.getTriangleVertex(triangle, i),
                triangulation.getTriangleVertex(triangle, (i + 1) % 3),
                triangulation.getTriangleVertex(triangle, (i + 2) % 3)));
        }
    }
    return smallest;
}

// The regularity of a triangle, 4 sqrt(3) area / (sum of squared edges), is 1 if it is equilateral,
// and 0 if it is degenerate.
static double meanRegularity(const PolygonTriangulation& triangulation)
{
    double sum = 0.0;
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        double sumOfSquaredEdges = 0.0;
        for (int i = 0; i < 3; ++i) {
            const Vector2Dd edge = triangulation.getTriangleVertex(triangle, (i + 1) % 3).subtract(
                triangulation.getTriangleVertex(triangle, i));
            sumOfSquaredEdges += edge.x() * edge.x() + edge.y() * edge.y();
        }
        sum += 4.0 * Math::sqrt(3.0) * triangulation.computeSignedArea(triangle) /
            sumOfSquaredEdges;
    }
    return sum / triangulation.getTriangleCount();
}

static void checkLongestEdge(const Polygon2D& polygon, const PolygonTriangulation& triangulation,
    const EdgeSet& edges)
{
    const double triangleArea =
        PolygonMeasurer::area(polygon) / ((int)RefinedTriangulator::DEFAULT_TRIANGLE_COUNT);
    const double desiredEdgeLength = Math::sqrt(4.0 * triangleArea / Math::sqrt(3.0));
    double longestEdge = 0.0;
    for (long i = 0; i < edges.size(); ++i) {
        const Vector2Dd& start = triangulation.getVertex(edges.get(i).start);
        const Vector2Dd& end = triangulation.getVertex(edges.get(i).end);
        longestEdge = Math::max(longestEdge, end.subtract(start).length());
    }
    // there is an edge longer than requested
    EXPECT_LE(longestEdge, REFINED_MAXIMUM_EDGE * desiredEdgeLength * (1.0 + 1e-9));
}

static void checkRefinement(const Polygon2D& polygon, const PolygonTriangulation& triangulation)
{
    const EdgeSet edges(triangulation);
    checkLongestEdge(polygon, triangulation, edges);
    if (smallestBoundaryAngle(triangulation, edges) >= REFINED_SAFE_INPUT_ANGLE) {
        // there is an angle below the guaranteed minimum
        EXPECT_GE(smallestAngle(triangulation), REFINED_MINIMUM_ANGLE);
    }
}

static const double CROSSINGS_VERTICES[][2] = {
    {16.0, 13.0}, {7.0, 6.0}, {20.0, 16.0}, {1.0, 20.0}, {6.0, 19.0},
    {7.0, 15.0}, {6.0, 19.0}, {1.0, 1.0}, {14.0, 7.0}
};

// Contour that crosses itself many times.
static void addCrossings(Polygon2D& polygon)
{
    const int count = (int)(sizeof(CROSSINGS_VERTICES) / sizeof(CROSSINGS_VERTICES[0]));
    for (int i = 0; i < count; ++i) {
        polygon.addVertex(CROSSINGS_VERTICES[i][0], CROSSINGS_VERTICES[i][1]);
    }
}

typedef void (*TriangulationCheck)(const Polygon2D&, const PolygonTriangulation&);

static void traceFailures(long previousFailures, const char* name)
{
    if (VitralTestCase::failures() != previousFailures) {
        printf("  in %s\n", name);
    }
}

// `check` is null if the algorithm does not have guarantees of its own.
static void checkExamples(const PolygonTriangulator& triangulator,
    const ArrayList<String>& exclusions, TriangulationCheck check)
{
    const ArrayList<String> names = PolygonTestFiles::names();
    ASSERT_GE(names.size(), MINIMUM_NUMBER_OF_EXAMPLES);
    for (long i = 0; i < names.size(); ++i) {
        if (exclusions.contains(names.get(i))) {
            continue;
        }
        const long previousFailures = VitralTestCase::failures();
        Polygon2D polygon;
        ASSERT_TRUE(PolygonTestFiles::read(names.get(i), polygon));
        const PolygonTriangulation triangulation = triangulator.triangulate(polygon);
        checkTriangulation(polygon, triangulation);
        if (check != NULL && triangulation.getTriangleCount() > 0) {
            check(polygon, triangulation);
        }
        traceFailures(previousFailures, names.get(i).c_str());
    }
}

// For the algorithms that support any polygon.
static void checkAllPolygons(const PolygonTriangulator& triangulator,
    TriangulationCheck check = NULL)
{
    checkExamples(triangulator, ArrayList<String>(), check);

    const long previousFailures = VitralTestCase::failures();
    Polygon2D polygon;
    addCrossings(polygon);
    const PolygonTriangulation triangulation = triangulator.triangulate(polygon);
    ASSERT_GT(triangulation.getTriangleCount(), 0);
    checkTriangulation(polygon, triangulation);
    if (check != NULL) {
        check(polygon, triangulation);
    }
    traceFailures(previousFailures, "crossings");
}

static void checkNoAddedVertices(const Polygon2D&, const PolygonTriangulation& triangulation)
{
    // there are added vertices
    EXPECT_EQ(triangulation.getInputVertexCount(), triangulation.getVertexCount());
}

TEST(PolygonTriangulatorTest, monotoneDecomposition)
{
    // 1. Arrange
    const ArrayList<String> exclusions = PolygonTestFiles::monotoneExclusions();
    ASSERT_GT(exclusions.size(), 0);

    // Action / Assert
    checkExamples(MonotoneDecompositionTriangulator(), exclusions, checkNoAddedVertices);
}

TEST(PolygonTriangulatorTest, earClipping)
{
    // 1. Arrange
    const ArrayList<String> exclusions = PolygonTestFiles::monotoneExclusions();
    ASSERT_GT(exclusions.size(), 0);

    // Action / Assert
    checkExamples(EarClippingTriangulator(), exclusions, checkNoAddedVertices);
}

TEST(PolygonTriangulatorTest, delaunay)
{
    // Action / Assert
    checkAllPolygons(DelaunayTriangulator());
}

TEST(PolygonTriangulatorTest, conforming)
{
    // Action / Assert
    checkAllPolygons(ConformingTriangulator());
}

TEST(PolygonTriangulatorTest, gabriel)
{
    // Action / Assert
    checkAllPolygons(GabrielTriangulator());
}

TEST(PolygonTriangulatorTest, delaunayRefinement)
{
    // Action / Assert
    checkAllPolygons(RefinedTriangulator(), checkRefinement);
}

static void checkRegularity(const Polygon2D&, const PolygonTriangulation& triangulation)
{
    // the triangles are not regular enough
    EXPECT_GE(meanRegularity(triangulation), OPTIMIZED_MINIMUM_REGULARITY);
}

TEST(PolygonTriangulatorTest, centroidalVoronoi)
{
    // Action / Assert
    checkAllPolygons(OptimizedTriangulator(), checkRegularity);
}

static void addSquare(Polygon2D& polygon, double minimum, double maximum, BOOLEAN isClockwise)
{
    polygon.addVertex(minimum, minimum);
    if (isClockwise) {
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

static void checkSquareWithHole(const PolygonTriangulator& triangulator,
    BOOLEAN isOuterClockwise, BOOLEAN isHoleClockwise)
{
    Polygon2D polygon;
    addSquare(polygon, 0.0, 4.0, isOuterClockwise);
    polygon.nextLoop();
    addSquare(polygon, 1.0, 3.0, isHoleClockwise);

    const PolygonTriangulation triangulation = triangulator.triangulate(polygon);

    EXPECT_EQ(8, triangulation.getInputVertexCount());
    EXPECT_EQ(8, triangulation.getVertexCount());
    EXPECT_EQ(8, triangulation.getTriangleCount());
    EXPECT_TRUE(triangulation.getVertex(4) == Vector2Dd(1.0, 1.0));
    double area = 0.0;
    for (long int i = 0; i < triangulation.getTriangleCount(); ++i) {
        EXPECT_GT(triangulation.computeSignedArea(i), 0.0);
        area += triangulation.computeSignedArea(i);
    }
    EXPECT_NEAR(12.0, area, 1e-12);
}

TEST(PolygonTriangulatorTest, MonotoneDecompositionCoversSquareWithHole)
{
    // 1. Arrange
    MonotoneDecompositionTriangulator triangulator;

    // Action / Assert
    checkSquareWithHole(triangulator, FALSE, TRUE);
    checkSquareWithHole(triangulator, FALSE, FALSE);
    checkSquareWithHole(triangulator, TRUE, TRUE);
    checkSquareWithHole(triangulator, TRUE, FALSE);
}

TEST(PolygonTriangulatorTest, EarClippingCoversSquareWithHole)
{
    // 1. Arrange
    EarClippingTriangulator triangulator;

    // Action / Assert
    checkSquareWithHole(triangulator, FALSE, TRUE);
    checkSquareWithHole(triangulator, FALSE, FALSE);
    checkSquareWithHole(triangulator, TRUE, TRUE);
    checkSquareWithHole(triangulator, TRUE, FALSE);
}

TEST(PolygonTriangulatorTest, MonotoneDecompositionOfEmptyPolygonHasNoTriangles)
{
    // 1. Arrange
    const Polygon2D polygon;
    MonotoneDecompositionTriangulator monotone;

    // Action
    const PolygonTriangulation triangulation = monotone.triangulate(polygon);

    // Assert
    EXPECT_EQ(0, triangulation.getVertexCount());
    EXPECT_EQ(0, triangulation.getTriangleCount());
}

TEST(PolygonTriangulatorTest, EarClippingOfEmptyPolygonHasNoTriangles)
{
    // 1. Arrange
    const Polygon2D polygon;
    EarClippingTriangulator earClipping;

    // Action
    const PolygonTriangulation triangulation = earClipping.triangulate(polygon);

    // Assert
    EXPECT_EQ(0, triangulation.getVertexCount());
    EXPECT_EQ(0, triangulation.getTriangleCount());
}

TEST(PolygonTriangulatorTest, AddedVerticesFollowTheOnesOfThePolygon)
{
    // 1. Arrange
    Polygon2D polygon;
    addSquare(polygon, 0.0, 2.0, FALSE);
    PolygonTriangulation triangulation(polygon);

    // Action
    const long initialTriangleCount = triangulation.getTriangleCount();
    const long addedVertex = triangulation.addVertex(Vector2Dd(1.0, 1.0));
    triangulation.addTriangle(0, 1, 4);

    // Assert
    EXPECT_EQ(0, initialTriangleCount);
    EXPECT_EQ(4, addedVertex);
    EXPECT_EQ(4, triangulation.getInputVertexCount());
    EXPECT_EQ(5, triangulation.getVertexCount());
    EXPECT_EQ(4, triangulation.getTriangleVertexIndex(0, 2));
    EXPECT_DOUBLE_EQ(1.0, triangulation.computeSignedArea(0));
}

// Signed area of the parallelogram of a, b and c.
static double cross(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& c)
{
    return (b.x() - a.x()) * (c.y() - a.y()) - (b.y() - a.y()) * (c.x() - a.x());
}

static BOOLEAN isOnSegment(const Vector2Dd& point, const Vector2Dd& start, const Vector2Dd& end,
    double tolerance)
{
    const Vector2Dd direction = end.subtract(start);
    const double length = direction.length();
    if (length == 0.0) {
        return point.subtract(start).length() <= tolerance;
    }
    const Vector2Dd offset = point.subtract(start);
    const double along = (offset.x() * direction.x() + offset.y() * direction.y()) / length;
    return Math::abs(cross(start, end, point)) / length <= tolerance &&
        along >= -tolerance && along <= length + tolerance;
}

static BOOLEAN isOnBoundary(const Polygon2D& polygon, const Vector2Dd& point, double tolerance)
{
    for (long i = 0; i < polygon.getLoops().size(); ++i) {
        const ArrayList<Vertex2D>& loop = polygon.getLoops().get(i)->getVertices();
        for (long j = 0; j < loop.size(); ++j) {
            const Vertex2D& a = loop.get(j);
            const Vertex2D& b = loop.get((j + 1) % loop.size());
            if (isOnSegment(point, Vector2Dd(a.getX(), a.getY()), Vector2Dd(b.getX(), b.getY()), tolerance)) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

static BOOLEAN isInClosedDomain(const Polygon2D& polygon, const Vector2Dd& point, double tolerance)
{
    return PolygonMeasurer::contains(polygon, point.x(), point.y()) || isOnBoundary(polygon, point, tolerance);
}

// Length of the parts of the segment in the polygon or on its boundary: the segment is cut where
// it crosses the edges of the polygon, and the middle of each part is tested.
static double lengthInDomain(const Polygon2D& polygon, const Vector2Dd& start, const Vector2Dd& end,
    double tolerance)
{
    ArrayList<double> cuts;
    cuts.add(0.0);
    cuts.add(1.0);
    long i;
    for (i = 0; i < polygon.getLoops().size(); ++i) {
        const ArrayList<Vertex2D>& loop = polygon.getLoops().get(i)->getVertices();
        for (long j = 0; j < loop.size(); ++j) {
            const Vector2Dd a(loop.get(j).getX(), loop.get(j).getY());
            const Vector2Dd b(loop.get((j + 1) % loop.size()).getX(), loop.get((j + 1) % loop.size()).getY());
            const double denominator = cross(Vector2Dd(), end.subtract(start), b.subtract(a));
            if (denominator != 0.0) {
                const double t = cross(Vector2Dd(), a.subtract(start), b.subtract(a)) / denominator;
                if (t > 0.0 && t < 1.0) {
                    cuts.add(t);
                }
            }
        }
    }
    cuts.sort(_NaturalOrderComparator<double>());
    const double length = end.subtract(start).length();
    double inside = 0.0;
    for (i = 0; i + 1 < cuts.size(); ++i) {
        const double middle = (cuts.get(i) + cuts.get(i + 1)) / 2.0;
        const Vector2Dd point(start.x() + middle * (end.x() - start.x()), start.y() + middle * (end.y() - start.y()));
        if (isInClosedDomain(polygon, point, tolerance)) {
            inside += (cuts.get(i + 1) - cuts.get(i)) * length;
        }
    }
    return inside;
}

// Whether the interiors of the segments cross at one point, clearly.
static BOOLEAN doCross(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& p, const Vector2Dd& q,
    double tolerance)
{
    const double abLength = b.subtract(a).length();
    const double pqLength = q.subtract(p).length();
    const double ap = cross(a, b, p) / abLength;
    const double aq = cross(a, b, q) / abLength;
    const double pa = cross(p, q, a) / pqLength;
    const double pb = cross(p, q, b) / pqLength;
    return ((ap > tolerance && aq < -tolerance) || (ap < -tolerance && aq > tolerance)) &&
        ((pa > tolerance && pb < -tolerance) || (pa < -tolerance && pb > tolerance));
}

static void checkConstraintVertex(const Polygon2D& polygon, const PolygonTriangulation& triangulation,
    const Vector2Dd& position, int vertex, double tolerance)
{
    if (isInClosedDomain(polygon, position, tolerance)) {
        // a constraint vertex in the polygon has no index
        ASSERT_GE(vertex, 0);
        // a constraint vertex has moved
        EXPECT_TRUE(triangulation.getVertex(vertex) == position);
        BOOLEAN isUsed = FALSE;
        for (long triangle = 0; triangle < triangulation.getTriangleCount() && !isUsed; ++triangle) {
            for (int corner = 0; corner < 3; ++corner) {
                isUsed = isUsed || triangulation.getTriangleVertexIndex(triangle, corner) == vertex;
            }
        }
        // a constraint vertex is not a vertex of the triangles
        EXPECT_TRUE(isUsed);
    }
    else if (!isOnBoundary(polygon, position, 1e3 * tolerance)) {
        // a constraint vertex outside of the polygon has an index
        EXPECT_EQ(-1, vertex);
    }
}

static void checkConstraints(const Polygon2D& polygon, const TriangulationConstraints& constraints,
    const PolygonTriangulation& triangulation)
{
    const BoundingBox2D box = PolygonMeasurer::boundingBox(polygon);
    const double tolerance = ON_SEGMENT_TOLERANCE * Math::max(box.width(), box.height());

    int i;
    for (i = 0; i < constraints.getPointCount(); ++i) {
        checkConstraintVertex(polygon, triangulation, constraints.getPoint(i),
            triangulation.getPointVertexIndex(i), tolerance);
    }
    for (i = 0; i < constraints.getSegmentCount(); ++i) {
        for (int end = 0; end < 2; ++end) {
            checkConstraintVertex(polygon, triangulation, constraints.getSegmentVertex(i, end),
                triangulation.getSegmentVertexIndex(i, end), tolerance);
        }
    }

    // Each edge, once, with the segment that it reports
    TreeMap<TriangulationEdge, int> edges;
    long triangle;
    int corner;
    for (triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (corner = 0; corner < 3; ++corner) {
            const int a = triangulation.getTriangleVertexIndex(triangle, corner);
            const int b = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
            const int segment = triangulation.getTriangleEdgeSegment(triangle, corner);
            edges.put(TriangulationEdge(Math::min(a, b), Math::max(a, b)), segment);
            if (segment >= 0) {
                // an edge is not on the segment that it reports
                EXPECT_TRUE(isOnSegment(triangulation.getVertex(a), constraints.getSegmentStart(segment),
                    constraints.getSegmentEnd(segment), tolerance) &&
                    isOnSegment(triangulation.getVertex(b), constraints.getSegmentStart(segment),
                    constraints.getSegmentEnd(segment), tolerance));
            }
        }
    }

    for (i = 0; i < constraints.getSegmentCount(); ++i) {
        const Vector2Dd& start = constraints.getSegmentStart(i);
        const Vector2Dd& end = constraints.getSegmentEnd(i);
        double covered = 0.0;
        const ArrayList<int> segments = edges.values();
        long k = 0;
        const TreeSet<TriangulationEdge> keys = edges.keySet();
        for (Iterator<TriangulationEdge> iterator = keys.iterator(); iterator.hasNext();) {
            const TriangulationEdge edge = iterator.next();
            const Vector2Dd& a = triangulation.getVertex(edge.start);
            const Vector2Dd& b = triangulation.getVertex(edge.end);
            const int segment = segments.get(k++);
            if (segment >= 0 && isOnSegment(a, start, end, tolerance) &&
                    isOnSegment(b, start, end, tolerance)) {
                covered += b.subtract(a).length();
            }
        }
        // the segment is not covered by constrained edges
        EXPECT_NEAR(lengthInDomain(polygon, start, end, tolerance), covered, 1e3 * tolerance);

        if (start == end) {
            continue;
        }
        for (triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            for (corner = 0; corner < 3; ++corner) {
                // the triangle crosses the segment
                EXPECT_FALSE(doCross(triangulation.getTriangleVertex(triangle, corner),
                    triangulation.getTriangleVertex(triangle, (corner + 1) % 3), start, end, tolerance));
            }
        }
    }
}

// The circle of each triangle does not have inside the opposite vertex of a neighbor, unless
// the edge between them is on the boundary or on a constraint.
static void checkLocallyDelaunay(const Polygon2D&, const TriangulationConstraints&,
    const PolygonTriangulation& triangulation)
{
    TreeMap<TriangulationEdge, int> opposite;
    long triangle;
    int corner;
    for (triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (corner = 0; corner < 3; ++corner) {
            opposite.put(TriangulationEdge(triangulation.getTriangleVertexIndex(triangle, corner),
                triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3)),
                triangulation.getTriangleVertexIndex(triangle, (corner + 2) % 3));
        }
    }
    for (triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (corner = 0; corner < 3; ++corner) {
            if (triangulation.isTriangleEdgeOnBoundary(triangle, corner) ||
                    triangulation.getTriangleEdgeSegment(triangle, corner) >= 0) {
                continue;
            }
            const int a = triangulation.getTriangleVertexIndex(triangle, corner);
            const int b = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
            const Vector2Dd& pa = triangulation.getVertex(a);
            const Vector2Dd& pb = triangulation.getVertex(b);
            const Vector2Dd& pc = triangulation.getVertex(triangulation.getTriangleVertexIndex(triangle, (corner + 2) % 3));
            const Vector2Dd& pd = triangulation.getVertex(*opposite.get(TriangulationEdge(b, a)));
            // In-circle determinant, relative to the size of the triangles
            const double adx = pa.x() - pd.x();
            const double ady = pa.y() - pd.y();
            const double bdx = pb.x() - pd.x();
            const double bdy = pb.y() - pd.y();
            const double cdx = pc.x() - pd.x();
            const double cdy = pc.y() - pd.y();
            const double determinant = (adx * adx + ady * ady) * (bdx * cdy - cdx * bdy) -
                (bdx * bdx + bdy * bdy) * (adx * cdy - cdx * ady) +
                (cdx * cdx + cdy * cdy) * (adx * bdy - bdx * ady);
            const double scale = Math::max(adx * adx + ady * ady,
                Math::max(bdx * bdx + bdy * bdy, cdx * cdx + cdy * cdy));
            // the edge of the triangle is not locally Delaunay
            EXPECT_LE(determinant, 1e-9 * scale * scale);
        }
    }
}

// Smallest angle, in degrees, between edges on the boundary or on a constraint that share a vertex.
static double smallestInputAngle(const PolygonTriangulation& triangulation)
{
    const double pi = Math::PI;
    ArrayList<ArrayList<double> > directions;
    long i;
    for (i = 0; i < triangulation.getVertexCount(); ++i) {
        directions.add(ArrayList<double>());
    }
    TreeSet<TriangulationEdge> edges;
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (int corner = 0; corner < 3; ++corner) {
            const int a = triangulation.getTriangleVertexIndex(triangle, corner);
            const int b = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
            if ((triangulation.isTriangleEdgeOnBoundary(triangle, corner) ||
                    triangulation.getTriangleEdgeSegment(triangle, corner) >= 0) &&
                    edges.add(TriangulationEdge(Math::min(a, b), Math::max(a, b)))) {
                const Vector2Dd vector = triangulation.getVertex(b).subtract(triangulation.getVertex(a));
                const double direction = atan2(vector.y(), vector.x());
                directions.get(a).add(direction);
                directions.get(b).add(direction > 0.0 ? direction - pi : direction + pi);
            }
        }
    }
    double smallest = 2.0 * pi;
    for (i = 0; i < directions.size(); ++i) {
        ArrayList<double>& angles = directions.get(i);
        angles.sort(_NaturalOrderComparator<double>());
        for (long j = 0; j < angles.size(); ++j) {
            const double next = j + 1 < angles.size() ? angles.get(j + 1) : angles.get(0) + 2.0 * pi;
            smallest = Math::min(smallest, next - angles.get(j));
        }
    }
    return Math::toDegrees(smallest);
}

// The guarantees of the refinement, with the constraints as part of the input.
static void checkConstrainedRefinement(const Polygon2D& polygon, const TriangulationConstraints&,
    const PolygonTriangulation& triangulation)
{
    checkLongestEdge(polygon, triangulation, EdgeSet(triangulation));
    if (smallestInputAngle(triangulation) >= REFINED_SAFE_INPUT_ANGLE) {
        // there is an angle below the guaranteed minimum
        EXPECT_GE(smallestAngle(triangulation), REFINED_MINIMUM_ANGLE);
    }
}

// The constraint points are vertices of the result at their positions, that checkConstraints
// verifies: there is nothing else that may have moved.
typedef void (*ConstrainedTriangulationCheck)(const Polygon2D&, const TriangulationConstraints&,
    const PolygonTriangulation&);

static void checkConstraintExamples(const PolygonTriangulator& triangulator, const String& method,
    ConstrainedTriangulationCheck check = NULL)
{
    const ArrayList<String> names = PolygonTestFiles::names();
    const ArrayList<String> exclusions = PolygonTestFiles::constraintExclusions(method);
    long constrained = 0;
    for (long i = 0; i < names.size(); ++i) {
        const long previousFailures = VitralTestCase::failures();
        Polygon2D polygon;
        TriangulationConstraints constraints;
        ASSERT_TRUE(PolygonTestFiles::read(names.get(i), polygon, constraints));
        if (constraints.isEmpty()) {
            continue;
        }
        ++constrained;
        if (exclusions.contains(names.get(i))) {
            continue;
        }
        const PolygonTriangulation triangulation = triangulator.triangulate(polygon, constraints);
        checkCoverage(polygon, triangulation, EdgeSet(triangulation));
        checkConstraints(polygon, constraints, triangulation);
        if (check != NULL) {
            check(polygon, constraints, triangulation);
        }
        traceFailures(previousFailures, names.get(i).c_str());
    }
    EXPECT_GE(constrained, MINIMUM_NUMBER_OF_CONSTRAINT_EXAMPLES);
}

// Without constraints, both entry points give the same vertices and triangles.
static void checkEmptyConstraints(const PolygonTriangulator& triangulator,
    const ArrayList<String>& exclusions)
{
    const ArrayList<String> names = PolygonTestFiles::names();
    for (long i = 0; i < names.size(); ++i) {
        if (exclusions.contains(names.get(i))) {
            continue;
        }
        const long previousFailures = VitralTestCase::failures();
        Polygon2D polygon;
        ASSERT_TRUE(PolygonTestFiles::read(names.get(i), polygon));
        const PolygonTriangulation expected = triangulator.triangulate(polygon);
        const PolygonTriangulation result = triangulator.triangulate(polygon, TriangulationConstraints());
        ASSERT_EQ(expected.getVertexCount(), result.getVertexCount());
        ASSERT_EQ(expected.getTriangleCount(), result.getTriangleCount());
        long j;
        for (j = 0; j < expected.getVertexCount(); ++j) {
            EXPECT_TRUE(expected.getVertex(j) == result.getVertex(j));
        }
        for (j = 0; j < expected.getTriangleCount(); ++j) {
            for (int corner = 0; corner < 3; ++corner) {
                EXPECT_EQ(expected.getTriangleVertexIndex(j, corner), result.getTriangleVertexIndex(j, corner));
            }
        }
        traceFailures(previousFailures, names.get(i).c_str());
    }
}

TEST(PolygonTriangulatorTest, ConstraintVerticesFollowTheOnesOfThePolygon)
{
    // 1. Arrange
    Polygon2D polygon;
    addSquare(polygon, 0.0, 4.0, FALSE);
    TriangulationConstraints constraints;
    const int crossing = constraints.addSegment(-1.0, 2.0, 5.0, 2.0);
    const int inside = constraints.addSegment(1.0, 1.0, 0.0, 0.0);
    const int point = constraints.addPoint(3.0, 3.0);
    const int outside = constraints.addPoint(9.0, 9.0);

    // Action
    const PolygonTriangulation triangulation = DelaunayTriangulator().triangulate(polygon, constraints);

    // Assert
    EXPECT_EQ(4, triangulation.getInputVertexCount());
    EXPECT_EQ(2, triangulation.getConstraintVertexCount());
    EXPECT_EQ(-1, triangulation.getSegmentVertexIndex(crossing, 0));
    EXPECT_EQ(-1, triangulation.getSegmentVertexIndex(crossing, 1));
    EXPECT_EQ(4, triangulation.getSegmentVertexIndex(inside, 0));
    EXPECT_EQ(0, triangulation.getSegmentVertexIndex(inside, 1));
    EXPECT_EQ(5, triangulation.getPointVertexIndex(point));
    EXPECT_EQ(-1, triangulation.getPointVertexIndex(outside));
    EXPECT_EQ(8, triangulation.getVertexCount());
}

TEST(PolygonTriangulatorTest, monotoneDecompositionWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(MonotoneDecompositionTriangulator(), String("monotone"));
    checkEmptyConstraints(MonotoneDecompositionTriangulator(), PolygonTestFiles::monotoneExclusions());
}

TEST(PolygonTriangulatorTest, earClippingWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(EarClippingTriangulator(), String("earclipping"));
    checkEmptyConstraints(EarClippingTriangulator(), PolygonTestFiles::monotoneExclusions());
}

TEST(PolygonTriangulatorTest, delaunayWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(DelaunayTriangulator(), String("delaunay"), checkLocallyDelaunay);
    checkEmptyConstraints(DelaunayTriangulator(), ArrayList<String>());
}

TEST(PolygonTriangulatorTest, conformingWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(ConformingTriangulator(), String("conforming"));
    checkEmptyConstraints(ConformingTriangulator(), ArrayList<String>());
}

TEST(PolygonTriangulatorTest, gabrielWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(GabrielTriangulator(), String("gabriel"));
    checkEmptyConstraints(GabrielTriangulator(), ArrayList<String>());
}

TEST(PolygonTriangulatorTest, delaunayRefinementWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(RefinedTriangulator(), String("refined"), checkConstrainedRefinement);
    checkEmptyConstraints(RefinedTriangulator(), ArrayList<String>());
}

TEST(PolygonTriangulatorTest, centroidalVoronoiWithConstraints)
{
    // Action / Assert
    checkConstraintExamples(OptimizedTriangulator(), String("optimized"));
    checkEmptyConstraints(OptimizedTriangulator(), ArrayList<String>());
}

VITRAL_TEST_MAIN()
