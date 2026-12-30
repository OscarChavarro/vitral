// References:
// [LLOY1982] Lloyd, S. P. "Least Squares Quantization in PCM". IEEE
//     Transactions on Information Theory 28(2), 1982, pp. 129-137.
// [DU1999] Du, Q., Faber, V. and Gunzburger, M. "Centroidal Voronoi
//     Tessellations: Applications and Algorithms". SIAM Review 41(4), 1999,
//     pp. 637-676.
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.centroidalVoronoi;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._BoundaryEdge;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._InteriorConstraints;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarConstructions;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandleMap;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement.RefinedTriangulator;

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
public class OptimizedTriangulator extends RefinedTriangulator {
    public static final int DEFAULT_LLOYD_ITERATIONS = 50;

    private final int lloydIterations;

    public OptimizedTriangulator() {
        this(0.0);
    }

    public OptimizedTriangulator(double edgeLength) {
        this(edgeLength, DEFAULT_TRIANGLE_COUNT);
    }

    public OptimizedTriangulator(double edgeLength, int targetTriangleCount) {
        this(edgeLength, targetTriangleCount, DEFAULT_LLOYD_ITERATIONS);
    }

    public OptimizedTriangulator(double edgeLength, int targetTriangleCount, int lloydIterations) {
        super(edgeLength, targetTriangleCount);
        this.lloydIterations = lloydIterations;
    }

    /** One point inside each region enclosed by the boundary. */
    private static ArrayList<Vector2Dd> findInteriorSeeds(_ConstrainedMesh mesh) {
        ArrayList<Vector2Dd> seeds = new ArrayList<>();
        _HandleMap<_DelaunayMeshFaceBase2, Boolean> visited = new _HandleMap<>(() -> false);
        for (_DelaunayMeshFaceBase2 start : mesh.finiteFaceHandles()) {
            if (!start.isInDomain() || visited.get(start)) {
                continue;
            }
            visited.set(start, true);
            _DelaunayMeshFaceBase2 largest = start;
            ArrayList<_DelaunayMeshFaceBase2> pending = new ArrayList<>();
            pending.add(start);
            while (!pending.isEmpty()) {
                _DelaunayMeshFaceBase2 face = pending.get(pending.size() - 1);
                pending.remove(pending.size() - 1);
                if (_ConstrainedMesh.signedArea(mesh, face) > _ConstrainedMesh.signedArea(mesh, largest)) {
                    largest = face;
                }
                for (int i = 0; i < 3; ++i) {
                    _DelaunayMeshFaceBase2 neighbor = face.neighbor(i);
                    if (!face.isConstrained(i) && !visited.get(neighbor)) {
                        visited.set(neighbor, true);
                        pending.add(neighbor);
                    }
                }
            }
            seeds.add(_PlanarConstructions.centroid(
                largest.vertex(0).point(), largest.vertex(1).point(), largest.vertex(2).point()));
        }
        return seeds;
    }

    @Override
    protected void buildMesh(
        ArrayList<_BoundaryEdge> boundary, _InteriorConstraints interior, _ConstrainedMesh mesh) {
        super.buildMesh(boundary, interior, mesh);
        if (lloydIterations > 0) {
            _LloydMethod.optimizeWithLloydMethod(mesh, lloydIterations, findInteriorSeeds(mesh), interior.getPoints());
            _ConstrainedMesh.markDomain(boundary, interior, mesh);
        }
    }
}
