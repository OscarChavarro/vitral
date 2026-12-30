// References:
// [LLOY1982] Lloyd, S. P. "Least Squares Quantization in PCM". IEEE
//     Transactions on Information Theory 28(2), 1982, pp. 129-137.
// [DU1999] Du, Q., Faber, V. and Gunzburger, M. "Centroidal Voronoi
//     Tessellations: Applications and Algorithms". SIAM Review 41(4), 1999,
//     pp. 637-676.
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _BoundaryEdge } from "../basicTriangulationRoutines/_BoundaryEdge.js";
import { _ConstrainedMesh } from "../basicTriangulationRoutines/_ConstrainedMesh.js";
import type { _InteriorConstraints } from "../basicTriangulationRoutines/_InteriorConstraints.js";
import type { _DelaunayMeshFaceBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import { _PlanarConstructions } from "../basicTriangulationRoutines/planar/_PlanarConstructions.js";
import { _HandleMap } from "../basicTriangulationRoutines/triangulationDataStructure/_HandleMap.js";
import { RefinedTriangulator } from "../delaunayRefinement/RefinedTriangulator.js";
import { _LloydMethod } from "./_LloydMethod.js";

/**
Delaunay refinement followed by Lloyd smoothing of interior vertices. The second stage is the
"Method I" of section [LLOY1982].VI, as described for any dimension in section [DU1999].5.2. It
is applied to a triangulation with constraints with the bounded Voronoi diagram from section
[TOUR2010b].2 and the iteration from section [TOUR2010b].3, where the vertices of the boundary
do not move. The mesh is not refined again after it, so the bound of the angles of the first
stage is not guaranteed.

See `_LloydMethod`, `_LloydIteration`, `_CentroidRelocation` and
`_BoundedVoronoiDiagram`.
*/
export class OptimizedTriangulator extends RefinedTriangulator {
    public static readonly DEFAULT_LLOYD_ITERATIONS: number = 50;

    private readonly lloydIterations: number;

    public constructor(
        edgeLength = 0.0,
        targetTriangleCount: number = RefinedTriangulator.DEFAULT_TRIANGLE_COUNT,
        lloydIterations: number = OptimizedTriangulator.DEFAULT_LLOYD_ITERATIONS,
    ) {
        super(edgeLength, targetTriangleCount);
        this.lloydIterations = lloydIterations;
    }

    /** One point inside each region enclosed by the boundary. */
    private static findInteriorSeeds(mesh: _ConstrainedMesh): Vector2Dd[] {
        const seeds: Vector2Dd[] = [];
        const visited = new _HandleMap<_DelaunayMeshFaceBase2, boolean>(() => false);
        for (const start of mesh.finiteFaceHandles()) {
            if (!start.isInDomain() || visited.get(start)) {
                continue;
            }
            visited.set(start, true);
            let largest = start;
            const pending: _DelaunayMeshFaceBase2[] = [];
            pending.push(start);
            while (pending.length > 0) {
                const face = pending.pop()!;
                if (_ConstrainedMesh.signedArea(mesh, face) > _ConstrainedMesh.signedArea(mesh, largest)) {
                    largest = face;
                }
                for (let i = 0; i < 3; ++i) {
                    const neighbor = face.neighbor(i);
                    if (!face.isConstrained(i) && !visited.get(neighbor)) {
                        visited.set(neighbor, true);
                        pending.push(neighbor);
                    }
                }
            }
            seeds.push(
                _PlanarConstructions.centroid(
                    largest.vertex(0).point(),
                    largest.vertex(1).point(),
                    largest.vertex(2).point(),
                ),
            );
        }
        return seeds;
    }

    protected override buildMesh(
        boundary: readonly _BoundaryEdge[],
        interior: _InteriorConstraints,
        mesh: _ConstrainedMesh,
    ): void {
        super.buildMesh(boundary, interior, mesh);
        if (this.lloydIterations > 0) {
            _LloydMethod.optimizeWithLloydMethod(
                mesh,
                this.lloydIterations,
                OptimizedTriangulator.findInteriorSeeds(mesh),
                interior.getPoints(),
            );
            _ConstrainedMesh.markDomain(boundary, interior, mesh);
        }
    }
}
