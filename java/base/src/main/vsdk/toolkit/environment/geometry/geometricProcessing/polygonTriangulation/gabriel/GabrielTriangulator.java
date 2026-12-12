// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.gabriel;

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._BoundaryEdge;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMeshTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._InteriorConstraints;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments._DiametralCircleCriterion;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments._TriangulationConformer2;

/**
Boundary edges are split until their diametral circles are empty, that is, until no edge is
encroached as defined in section [RUPP1995].2. Those edges are in the Gabriel graph of the
vertices.

It is the first of the two rules of the refinement of section [SHEW2000].3, with the clusters of
section [SHEW2000].6 for the small angles, and it is the state of the algorithm of section
[SHEW2002].3.1 before splitting its first triangle (figure [SHEW2002].6). All the triangles are
Delaunay. See `_TriangulationConformer2` and `_DiametralCircleCriterion`.
*/
public class GabrielTriangulator extends _ConstrainedMeshTriangulator {
    @Override
    protected void buildMesh(
        ArrayList<_BoundaryEdge> boundary, _InteriorConstraints interior, _ConstrainedMesh mesh) {
        _ConstrainedMesh.insertBoundary(boundary, 0.0, mesh);
        _ConstrainedMesh.insertInteriorConstraints(interior, 0.0, mesh);
        new _TriangulationConformer2(mesh, new _DiametralCircleCriterion()).makeConforming();
        _ConstrainedMesh.markDomain(boundary, interior, mesh);
    }
}
