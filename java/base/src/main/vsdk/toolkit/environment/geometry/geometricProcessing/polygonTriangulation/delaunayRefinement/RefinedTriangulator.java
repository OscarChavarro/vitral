// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement;

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._BoundaryEdge;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMeshTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._InteriorConstraints;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._MarkDomainInTriangulation;

/**
Delaunay refinement: bounded angles and bounded edge length. Vertices are added in the boundary
and in the interior of the polygon.

It is the algorithm of section [RUPP1995].2, with the handling of the small angles of section
[SHEW2000].6. See `_DelaunayTerminator`, which has the correspondence with the pseudo-code of
appendix [SHEW2002].A, and `_DelaunayMeshSizeCriteria2`. The boundary is previously divided in
pieces of the desired length, which is not in the articles.

When the polygon has small angles, some triangles near them may have angles that are smaller than
the bound. Section [SHEW2000].2 proves that it is not always possible to avoid them.
*/
public class RefinedTriangulator extends _ConstrainedMeshTriangulator {
    public static final int DEFAULT_TRIANGLE_COUNT = 150;

    /**
    Squared sine of the smallest angle (20.7 degrees). It is the largest bound for which the
    refinement is proven to finish: B = sqrt(2) in theorem 2 of section [SHEW2000].4.
    */
    private static final double MINIMUM_ANGLE_BOUND = 0.125;

    /** Longest edge accepted in a triangle, relative to the desired edge length. */
    private static final double EDGE_LENGTH_TOLERANCE = 1.4;

    private final double edgeLength;
    private final int targetTriangleCount;

    public RefinedTriangulator() {
        this(0.0);
    }

    public RefinedTriangulator(double edgeLength) {
        this(edgeLength, DEFAULT_TRIANGLE_COUNT);
    }

    /**
    When the desired edge length is zero, it is derived from the area of the polygon
    and the approximate number of triangles.
    */
    public RefinedTriangulator(double edgeLength, int targetTriangleCount) {
        this.edgeLength = edgeLength;
        this.targetTriangleCount = targetTriangleCount;
    }

    private double chooseEdgeLength(ArrayList<_BoundaryEdge> boundary) {
        if (edgeLength > 0.0) {
            return edgeLength;
        }
        _ConstrainedMesh mesh = new _ConstrainedMesh();
        _ConstrainedMesh.insertBoundary(boundary, 0.0, mesh);
        _MarkDomainInTriangulation.markDomainInTriangulation(mesh);
        double triangleArea = _ConstrainedMesh.interiorArea(mesh) / targetTriangleCount;
        return Math.sqrt(4.0 * triangleArea / Math.sqrt(3.0));
    }

    @Override
    protected void buildMesh(
        ArrayList<_BoundaryEdge> boundary, _InteriorConstraints interior, _ConstrainedMesh mesh) {
        double desiredEdgeLength = chooseEdgeLength(boundary);
        _ConstrainedMesh.insertBoundary(boundary, desiredEdgeLength, mesh);
        _ConstrainedMesh.insertInteriorConstraints(interior, desiredEdgeLength, mesh);
        _ConstrainedMesh.markDomain(boundary, interior, mesh);
        _DelaunayTerminator.refineDelaunayMesh(mesh,
            new _DelaunayMeshSizeCriteria2(MINIMUM_ANGLE_BOUND, EDGE_LENGTH_TOLERANCE * desiredEdgeLength));
    }
}
