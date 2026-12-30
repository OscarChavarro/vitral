package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.reconstruction;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.TriangulationConstraints;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuitySegment;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuityTable;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.PlanarClipping;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver.WorkerScratch;

/**
The local pass of one patch ([LISC1993] section 6; doc/discontinuityMeshing.md,
"Local pass"): the patch polygon triangulated in its frame with the
discontinuity segments as constraint segments and the corners of the leaf
elements as constraint points, and a quadratic radiance on every triangle.
The node values (LinkShader) are shared by the neighbor triangles, except
across a contact (D0) segment, where each side takes the values of its own
leaves. A uniform grid over the triangles finds the one of a point.

It is built in three steps, so that the solver can spread the costly node
values of all the patches over its workers: the constructor triangulates and
places the nodes; shadeNodes computes the values of a range of nodes (ranges
that do not overlap can be shaded at the same time); finish builds the
triangles and the grid. Immutable once finished.
*/
public final class LocalMesh {
    // A node off a D0 edge is looked up this fraction of the way to the centroid of its triangle
    private static final double SIDE_OFFSET = 1.0e-3;

    /// BORROW: patch mesh that owns this local mesh; outlives it.
    private final PatchMesh meshRef;
    /// OWN: the elements belong to this object; released with it.
    private final ArrayList<QuadraticTriangle> triangles;
    private double minimumX;
    private double minimumY;
    private double cellWidth;
    private double cellHeight;
    private int columns;
    private int rows;
    private int[] cellStart; // rows * columns + 1 offsets into cellTriangles
    private int[] cellTriangles;

    // Between the constructor and finish
    private ArrayList<Vector2Dd> nodePoint;
    /// ARENA: leaves of the element trees of the patch mesh; released with it.
    private ArrayList<TriangleElement> nodeLeaf;
    private ArrayList<Boolean> nodeShared;
    private ColorRgb[] nodeValue;
    private ArrayList<Integer> triangleNodes; // 6 per triangle
    private ArrayList<Vector2Dd> triangleCorners; // 3 per triangle

    /** The corners of the leaves of an element tree, in tree order */
    /// BORROW: `elementRef`, `cornersRef`: valid during the call.
    private static void collectCorners(TriangleElement elementRef, ArrayList<Vector2Dd> cornersRef) {
        if ( elementRef.isLeaf() ) {
            for ( int k = 0; k < 3; k++ ) {
                cornersRef.add(elementRef.getPlaneVertex(k));
            }
            return;
        }
        for ( int i = 0; i < elementRef.getNumberOfChildren(); i++ ) {
            collectCorners(elementRef.getChild(i), cornersRef);
        }
    }

    /** Triangulates the patch and places the nodes, without values yet */
    /// BORROW: `inMeshRef`: kept in attribute `meshRef` (see its owner).
    public LocalMesh(PatchMesh inMeshRef, PolygonTriangulator triangulator) {
        meshRef = inMeshRef;
        triangles = new ArrayList<>();
        minimumX = 0.0;
        minimumY = 0.0;
        cellWidth = 1.0;
        cellHeight = 1.0;
        columns = 0;
        rows = 0;
        cellStart = new int[0];
        cellTriangles = new int[0];
        nodePoint = new ArrayList<>();
        nodeLeaf = new ArrayList<>();
        nodeShared = new ArrayList<>();
        triangleNodes = new ArrayList<>();
        triangleCorners = new ArrayList<>();

        final Polygon2D polygon = new Polygon2D();
        PlanarClipping.setPolygon(meshRef.getOutline(), polygon);
        final TriangulationConstraints constraints = new TriangulationConstraints();
        final DiscontinuityTable table = meshRef.getDiscontinuities();
        for ( int i = 0; i < table.getNumberOfSegments(); i++ ) {
            final DiscontinuitySegment segment = table.getSegment(i);
            constraints.addSegment(segment.getStart().x(), segment.getStart().y(), segment.getEnd().x(), segment.getEnd().y());
        }
        final ArrayList<Vector2Dd> corners = new ArrayList<>();
        for ( int i = 0; i < meshRef.getNumberOfRoots(); i++ ) {
            collectCorners(meshRef.getRoot(i), corners);
        }
        for ( int i = 0; i < corners.size(); i++ ) {
            constraints.addPoint(corners.get(i).x(), corners.get(i).y());
        }
        final PolygonTriangulation triangulation = triangulator.triangulate(polygon, constraints);
        final int numberOfTriangles = triangulation.getTriangleCount();
        final int numberOfVertices = triangulation.getVertexCount();

        // Nodes: one per vertex and one per edge, but per triangle when on a D0 segment
        final boolean[] vertexOnContact = new boolean[numberOfVertices];
        final int[] vertexNode = new int[numberOfVertices];
        // Edges from a vertex to a higher one: the other vertex and the node of the midpoint
        final ArrayList<ArrayList<Integer>> edgeOther = new ArrayList<>(numberOfVertices);
        final ArrayList<ArrayList<Integer>> edgeNode = new ArrayList<>(numberOfVertices);
        for ( int v = 0; v < numberOfVertices; v++ ) {
            vertexOnContact[v] = false;
            vertexNode[v] = -1;
            edgeOther.add(new ArrayList<>());
            edgeNode.add(new ArrayList<>());
        }
        for ( int t = 0; t < numberOfTriangles; t++ ) {
            for ( int k = 0; k < 3; k++ ) {
                final int segment = triangulation.getTriangleEdgeSegment(t, k);
                if ( segment >= 0 && table.getSegment(segment).getType() == DiscontinuitySegment.Type.D0 ) {
                    vertexOnContact[triangulation.getTriangleVertexIndex(t, k)] = true;
                    vertexOnContact[triangulation.getTriangleVertexIndex(t, (k + 1) % 3)] = true;
                }
            }
        }
        final double tolerance = meshRef.getLengthTolerance();
        for ( int t = 0; t < numberOfTriangles; t++ ) {
            Vector2Dd centroid = new Vector2Dd(0.0, 0.0);
            for ( int k = 0; k < 3; k++ ) {
                centroid = centroid.add(triangulation.getTriangleVertex(t, k));
                triangleCorners.add(triangulation.getTriangleVertex(t, k));
            }
            centroid = centroid.multiply(1.0 / 3.0);
            for ( int k = 0; k < 6; k++ ) {
                final int a = triangulation.getTriangleVertexIndex(t, k % 3);
                final int b = triangulation.getTriangleVertexIndex(t, (k + 1) % 3);
                Vector2Dd point = triangulation.getVertex(a);
                final boolean shared;
                int found = -1;
                if ( k < 3 ) {
                    shared = !vertexOnContact[a];
                    if ( shared ) {
                        found = vertexNode[a];
                    }
                }
                else {
                    point = point.add(triangulation.getVertex(b)).multiply(0.5);
                    final int segment = triangulation.getTriangleEdgeSegment(t, k - 3);
                    shared = segment < 0 || table.getSegment(segment).getType() != DiscontinuitySegment.Type.D0;
                    if ( shared ) {
                        final int low = a < b ? a : b;
                        final int high = a < b ? b : a;
                        final ArrayList<Integer> others = edgeOther.get(low);
                        for ( int e = 0; e < others.size(); e++ ) {
                            if ( others.get(e) == high ) {
                                found = edgeNode.get(low).get(e);
                            }
                        }
                    }
                }
                if ( found < 0 ) {
                    found = nodePoint.size();
                    nodePoint.add(point);
                    nodeShared.add(shared);
                    final Vector2Dd lookup = shared ? point : point.add(centroid.subtract(point).multiply(SIDE_OFFSET));
                    /// BORROW: result of `PatchMesh.leafAt`, result of `TriangleElement.leafAt`;
                    /// valid in this method.
                    TriangleElement leafRef = null;
                    for ( int r = 0; r < meshRef.getNumberOfRoots() && leafRef == null; r++ ) {
                        leafRef = meshRef.getRoot(r).leafAt(lookup, tolerance);
                    }
                    if ( leafRef == null ) {
                        leafRef = meshRef.leafAt(lookup);
                    }
                    nodeLeaf.add(leafRef);
                    if ( shared ) {
                        if ( k < 3 ) {
                            vertexNode[a] = found;
                        }
                        else {
                            final int low = a < b ? a : b;
                            edgeOther.get(low).add(a < b ? b : a);
                            edgeNode.get(low).add(found);
                        }
                    }
                }
                triangleNodes.add(found);
            }
        }

        nodeValue = new ColorRgb[nodePoint.size()];
        for ( int n = 0; n < nodeValue.length; n++ ) {
            nodeValue[n] = new ColorRgb();
        }
    }

    public int getNumberOfNodes() {
        return nodePoint.size();
    }

    /**
    Computes the values of the nodes first to last - 1
    @param recomputeVisibility for shading method D, see LinkShader
    */
    /// BORROW: `visibilityQueryRef`, `scratchRef`: valid during the call.
    public void shadeNodes(
        int first,
        int last,
        LinkShader.Method method,
        boolean recomputeVisibility,
        GalerkinVisibilityQuery visibilityQueryRef,
        WorkerScratch scratchRef,
        double epsilon) {
        for ( int n = first; n < last; n++ ) {
            if ( method == LinkShader.Method.METHOD_A && !nodeShared.get(n) ) {
                nodeValue[n] = nodeLeaf.get(n).getRadiance();
            }
            else {
                nodeValue[n] = LinkShader.radianceAt(
                    method, meshRef, nodeLeaf.get(n), nodePoint.get(n), recomputeVisibility, visibilityQueryRef, scratchRef, epsilon);
            }
        }
    }

    /** Builds the quadratic triangles from the node values and the grid; releases the nodes */
    public void finish() {
        final int numberOfTriangles = triangleNodes.size() / 6;
        final ColorRgb[] values = new ColorRgb[6];
        for ( int t = 0; t < numberOfTriangles; t++ ) {
            for ( int k = 0; k < 6; k++ ) {
                values[k] = nodeValue[triangleNodes.get(6 * t + k)];
            }
            triangles.add(new QuadraticTriangle(
                triangleCorners.get(3 * t),
                triangleCorners.get(3 * t + 1),
                triangleCorners.get(3 * t + 2),
                values));
        }
        buildGrid();
        // Fresh empty lists release the memory
        nodePoint = new ArrayList<>();
        nodeLeaf = new ArrayList<>();
        nodeShared = new ArrayList<>();
        nodeValue = new ColorRgb[0];
        triangleNodes = new ArrayList<>();
        triangleCorners = new ArrayList<>();
    }

    public int getNumberOfTriangles() {
        return triangles.size();
    }

    private int clampColumn(int c) {
        return c < 0 ? 0 : (c >= columns ? columns - 1 : c);
    }

    private int clampRow(int r) {
        return r < 0 ? 0 : (r >= rows ? rows - 1 : r);
    }

    /** The cell range of a box: range[0..3] = c0, c1, r0, r1 */
    private void cellRange(double x0, double x1, double y0, double y1, int[] range) {
        range[0] = clampColumn((int)Math.floor((x0 - minimumX) / cellWidth));
        range[1] = clampColumn((int)Math.floor((x1 - minimumX) / cellWidth));
        range[2] = clampRow((int)Math.floor((y0 - minimumY) / cellHeight));
        range[3] = clampRow((int)Math.floor((y1 - minimumY) / cellHeight));
    }

    private void buildGrid() {
        if ( triangles.size() == 0 ) {
            return;
        }
        double maximumX = triangles.get(0).getVertex(0).x();
        double maximumY = triangles.get(0).getVertex(0).y();
        minimumX = maximumX;
        minimumY = maximumY;
        for ( int t = 0; t < triangles.size(); t++ ) {
            for ( int k = 0; k < 3; k++ ) {
                final Vector2Dd p = triangles.get(t).getVertex(k);
                minimumX = p.x() < minimumX ? p.x() : minimumX;
                minimumY = p.y() < minimumY ? p.y() : minimumY;
                maximumX = p.x() > maximumX ? p.x() : maximumX;
                maximumY = p.y() > maximumY ? p.y() : maximumY;
            }
        }
        final int side = (int)Math.ceil(Math.sqrt((double)triangles.size()));
        columns = side;
        rows = side;
        cellWidth = (maximumX - minimumX) / columns;
        cellHeight = (maximumY - minimumY) / rows;
        cellWidth = cellWidth > 0.0 ? cellWidth : 1.0;
        cellHeight = cellHeight > 0.0 ? cellHeight : 1.0;
        final int[] counts = new int[rows * columns + 1];
        final int[] range = new int[4];
        cellStart = new int[rows * columns + 1];
        // Two passes: count, then fill
        for ( int pass = 0; pass < 2; pass++ ) {
            for ( int t = 0; t < triangles.size(); t++ ) {
                /// BORROW: element of `triangles`; valid in this method.
                final QuadraticTriangle triangleRef = triangles.get(t);
                double x0 = triangleRef.getVertex(0).x();
                double x1 = x0;
                double y0 = triangleRef.getVertex(0).y();
                double y1 = y0;
                for ( int k = 1; k < 3; k++ ) {
                    final Vector2Dd p = triangleRef.getVertex(k);
                    x0 = p.x() < x0 ? p.x() : x0;
                    x1 = p.x() > x1 ? p.x() : x1;
                    y0 = p.y() < y0 ? p.y() : y0;
                    y1 = p.y() > y1 ? p.y() : y1;
                }
                cellRange(x0, x1, y0, y1, range);
                for ( int r = range[2]; r <= range[3]; r++ ) {
                    for ( int c = range[0]; c <= range[1]; c++ ) {
                        final int cell = r * columns + c;
                        if ( pass == 1 ) {
                            cellTriangles[counts[cell]] = t;
                        }
                        counts[cell]++;
                    }
                }
            }
            if ( pass == 0 ) {
                int offset = 0;
                for ( int c = 0; c < rows * columns; c++ ) {
                    cellStart[c] = offset;
                    offset += counts[c];
                    counts[c] = cellStart[c];
                }
                cellStart[rows * columns] = offset;
                cellTriangles = new int[offset];
                for ( int i = 0; i < offset; i++ ) {
                    cellTriangles[i] = -1;
                }
            }
        }
    }

    /** The interpolated radiance at a point of the patch, in its frame */
    public ColorRgb radianceAt(Vector2Dd point) {
        if ( triangles.size() == 0 ) {
            return meshRef.leafAt(point).getRadiance();
        }
        final int[] range = new int[4];
        cellRange(point.x(), point.x(), point.y(), point.y(), range);
        final int cell = range[2] * columns + range[0];
        int best = -1;
        double bestSmallest = 0.0;
        final double[] lambda = new double[3];
        for ( int i = cellStart[cell]; i < cellStart[cell + 1]; i++ ) {
            final double smallest = triangles.get(cellTriangles[i]).barycentric(point, lambda);
            if ( best < 0 || smallest > bestSmallest ) {
                best = cellTriangles[i];
                bestSmallest = smallest;
                if ( smallest >= 0.0 ) {
                    break;
                }
            }
        }
        if ( best < 0 ) {
            return meshRef.leafAt(point).getRadiance();
        }
        triangles.get(best).barycentric(point, lambda);
        // A point just outside, by round off: the nearest point of the triangle
        double sum = 0.0;
        for ( int k = 0; k < 3; k++ ) {
            lambda[k] = lambda[k] > 0.0 ? lambda[k] : 0.0;
            sum += lambda[k];
        }
        for ( int k = 0; k < 3; k++ ) {
            lambda[k] = sum > 0.0 ? lambda[k] / sum : 1.0 / 3.0;
        }
        return triangles.get(best).valueAt(lambda);
    }
}
