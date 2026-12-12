package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;

/**
Tells whether an edge separates the domain from the outside: in CGAL, every constrained edge.
*/
public class _ConstrainedEdgeBorder {
    private final _ConstrainedMesh triangulation;

    public _ConstrainedEdgeBorder(_ConstrainedMesh triangulation) {
        this.triangulation = triangulation;
    }

    public boolean isBorder(_HandlePair<_DelaunayMeshFaceBase2, Integer> e) {
        return triangulation.isConstrained(e);
    }
}
