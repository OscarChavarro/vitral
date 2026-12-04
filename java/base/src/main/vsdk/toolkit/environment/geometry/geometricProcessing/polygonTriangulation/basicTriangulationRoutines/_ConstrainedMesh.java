package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

import java.util.ArrayList;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._ConstrainedDelaunayTriangulation2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarConstructions;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarTriangle;

/**
Triangulation shared by all the algorithms, and the operations on it that do
not belong to any of them.
*/
public class _ConstrainedMesh extends _ConstrainedDelaunayTriangulation2 {
    /**
    Splits long boundary edges into equal pieces close to the desired length.
    Edges are not split when the length is zero.
    */
    public static void insertBoundary(
        ArrayList<_BoundaryEdge> boundary, double edgeLength, _ConstrainedMesh mesh) {
        for (int edge = 0; edge < boundary.size(); ++edge) {
            Vector2Dd a = boundary.get(edge).start;
            Vector2Dd b = boundary.get(edge).end;
            int pieces = 1;
            if (edgeLength > 0.0) {
                double length = Math.sqrt(_PlanarConstructions.squaredDistance(a, b));
                pieces = Math.max(1, (int) Math.round(length / edgeLength));
            }
            _DelaunayMeshVertexBase2 previous = mesh.insert(a);
            for (int i = 1; i <= pieces; ++i) {
                double t = (double) i / pieces;
                Vector2Dd point = i == pieces ? new Vector2Dd(b) :
                                                new Vector2Dd(a.x + t * (b.x - a.x), a.y + t * (b.y - a.y));
                _DelaunayMeshVertexBase2 current = mesh.insert(point);
                if (current != previous) {
                    mesh.insertConstraint(previous, current);
                }
                previous = current;
            }
        }
    }

    public static double signedArea(_ConstrainedMesh mesh, _DelaunayMeshFaceBase2 face) {
        _PlanarTriangle triangle = mesh.triangle(face);
        return _PlanarConstructions.signedArea(triangle.corners[0], triangle.corners[1], triangle.corners[2]);
    }

    public static double interiorArea(_ConstrainedMesh mesh) {
        double area = 0.0;
        for (_DelaunayMeshFaceBase2 face : mesh.finiteFaceHandles()) {
            if (face.isInDomain()) {
                area += signedArea(mesh, face);
            }
        }
        return area;
    }
}
