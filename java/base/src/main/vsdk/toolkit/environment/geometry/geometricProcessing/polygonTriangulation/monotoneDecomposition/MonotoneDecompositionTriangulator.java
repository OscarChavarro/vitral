package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import java.util.ArrayList;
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
Seidel's algorithm [SEID1991]: divides the polygon in trapezoids, joins them in
monotone polygons, and triangulates each one of them. It does not add vertices.
The contours of the polygon must not cross, overlap or touch each other, or
themselves: a VSDKFatalException is thrown if that does not allow to finish, but
not all the invalid polygons are detected.

With n vertices and k contours the expected time is O(n log* n + k log n), the one of
the theorem 3 of [SEID1991].3. The order of the vertices and the decisions on points
and segments are exact.
*/
public class MonotoneDecompositionTriangulator implements PolygonTriangulator {
    /**
    Resulting triangle of a polygon triangulation. The three fields are
    0-based indices into the input polygon vertices, taken in the order the
    contours are traversed (all loops concatenated, first loop first).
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

    /**
    @param originalIndices receives the index in the input polygon of each
    vertex of the region
    @return number of vertices of the region
    */
    private int stage1PrepareAndOrder(_FilledRegion region, List<Integer> originalIndices) {
        ArrayList<List<_IndexedVertex>> contours = new ArrayList<>();
        contours.add(region.getOuter());
        contours.addAll(region.getHoles());

        int[] contourSizes = new int[contours.size()];
        for (int i = 0; i < contourSizes.length; i++) {
            contourSizes[i] = contours.get(i).size();
            for (_IndexedVertex vertex : contours.get(i)) {
                originalIndices.add(vertex.getOriginalIndex());
            }
        }

        double[] vertices = new double[2 * originalIndices.size()];
        int next = 0;
        for (List<_IndexedVertex> contour : contours) {
            for (_IndexedVertex vertex : contour) {
                vertices[next++] = vertex.getX();
                vertices[next++] = vertex.getY();
            }
        }

        return _SegmentTableBuilder.prepareSegments(
            vertices, originalIndices.size(), contourSizes, contourSizes.length);
    }

    private void stage2BootStrap(int numVertices) {
        for (int i = 1; i <= numVertices; ++i) {
            _Construct.setSegmentInserted(i, false);
        }
        _RandomSegmentOrder.generateRandomOrdering(numVertices);
    }

    private void stage3IncrementalBatchedInsertion(int numVertices) {
        buildTrapezoids(numVertices);
    }

    private void buildTrapezoids(int numVertices) {
        _Construct.constructTrapezoids(numVertices);
    }

    private void stage4FinalizeAndExtractTriangles(
        int numVertices, List<Integer> originalIndices, List<Triangle> out)
    {
        ArrayList<int[]> regionTriangles = new ArrayList<>();
        int nmonpoly = _Monotone.monotonateTrapezoids(numVertices);
        _Monotone.triangulateMonotonePolygons(numVertices, nmonpoly, regionTriangles);

        for (int[] triangle : regionTriangles) {
            // The Seidel decomposition numbers the vertices of the region from 1
            out.add(new Triangle(
                originalIndices.get(triangle[0] - 1),
                originalIndices.get(triangle[1] - 1),
                originalIndices.get(triangle[2] - 1)));
        }
    }

    @Override
    public PolygonTriangulation triangulate(Polygon2D input) {
        ArrayList<Triangle> triangles = new ArrayList<>();
        int triangleCount = triangulate(input, triangles);

        PolygonTriangulation triangulation = new PolygonTriangulation(input);
        for (int i = 0; i < triangleCount; ++i) {
            Triangle triangle = triangles.get(i);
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
    @param triangles receives the result, instead of its previous content
    @return number of triangles
    */
    public int triangulate(Polygon2D input, List<Triangle> triangles) {
        triangles.clear();
        for (_FilledRegion region : _FilledRegionFinder.find(input)) {
            ArrayList<Integer> originalIndices = new ArrayList<>();
            int previousCount = triangles.size();
            int numVertices = stage1PrepareAndOrder(region, originalIndices);
            stage2BootStrap(numVertices);
            stage3IncrementalBatchedInsertion(numVertices);
            stage4FinalizeAndExtractTriangles(numVertices, originalIndices, triangles);
            if (triangles.size() - previousCount !=
                numVertices + 2 * region.getHoles().size() - 2) {
                throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
            }
        }
        return triangles.size();
    }
}
