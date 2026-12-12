// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

import { Math } from "../../../../../../../java/lang/Math.js";
import type { _BoundaryEdge } from "../basicTriangulationRoutines/_BoundaryEdge.js";
import { _ConstrainedMesh } from "../basicTriangulationRoutines/_ConstrainedMesh.js";
import { _ConstrainedMeshTriangulator } from "../basicTriangulationRoutines/_ConstrainedMeshTriangulator.js";
import type { _InteriorConstraints } from "../basicTriangulationRoutines/_InteriorConstraints.js";
import { _MarkDomainInTriangulation } from "../basicTriangulationRoutines/constrainedDelaunay/_MarkDomainInTriangulation.js";
import { _DelaunayMeshSizeCriteria2 } from "./_DelaunayMeshSizeCriteria2.js";
import { _DelaunayTerminator } from "./_DelaunayTerminator.js";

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
export class RefinedTriangulator extends _ConstrainedMeshTriangulator {
    public static readonly DEFAULT_TRIANGLE_COUNT: number = 150;

    /**
    Squared sine of the smallest angle (20.7 degrees). It is the largest bound for which the
    refinement is proven to finish: B = sqrt(2) in theorem 2 of section [SHEW2000].4.
    */
    private static readonly MINIMUM_ANGLE_BOUND: number = 0.125;

    /** Longest edge accepted in a triangle, relative to the desired edge length. */
    private static readonly EDGE_LENGTH_TOLERANCE: number = 1.4;

    private readonly edgeLength: number;
    private readonly targetTriangleCount: number;

    /**
    When the desired edge length is zero, it is derived from the area of the polygon
    and the approximate number of triangles.
    */
    public constructor(edgeLength = 0.0, targetTriangleCount: number = RefinedTriangulator.DEFAULT_TRIANGLE_COUNT) {
        super();
        this.edgeLength = edgeLength;
        this.targetTriangleCount = targetTriangleCount;
    }

    protected override buildMesh(
        boundary: readonly _BoundaryEdge[],
        interior: _InteriorConstraints,
        mesh: _ConstrainedMesh,
    ): void {
        const desiredEdgeLength = this.chooseEdgeLength(boundary);
        _ConstrainedMesh.insertBoundary(boundary, desiredEdgeLength, mesh);
        _ConstrainedMesh.insertInteriorConstraints(interior, desiredEdgeLength, mesh);
        _ConstrainedMesh.markDomain(boundary, interior, mesh);
        _DelaunayTerminator.refineDelaunayMesh(
            mesh,
            new _DelaunayMeshSizeCriteria2(
                RefinedTriangulator.MINIMUM_ANGLE_BOUND,
                RefinedTriangulator.EDGE_LENGTH_TOLERANCE * desiredEdgeLength,
            ),
        );
    }

    private chooseEdgeLength(boundary: readonly _BoundaryEdge[]): number {
        if (this.edgeLength > 0.0) {
            return this.edgeLength;
        }
        const mesh = new _ConstrainedMesh();
        _ConstrainedMesh.insertBoundary(boundary, 0.0, mesh);
        _MarkDomainInTriangulation.markDomainInTriangulation(mesh);
        const triangleArea = _ConstrainedMesh.interiorArea(mesh) / this.targetTriangleCount;
        return Math.sqrt((4.0 * triangleArea) / Math.sqrt(3.0));
    }
}
