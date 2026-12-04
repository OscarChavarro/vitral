package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._ConstrainedTriangulationPlus2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationCwCcw2;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
Finds the edges that separate the interior of a polygon, defined by the even-odd
rule, from its exterior. Contours that cross or overlap are split where they do.
*/
public class _BoundaryExtractor {
    // `arrangement` keeps, for every edge, the number of contour edges that overlap on it.
    private static void insertContours(Polygon2D polygon, _ConstrainedTriangulationPlus2 arrangement) {
        for (int i = 0; i < polygon.loops.size(); ++i) {
            List<Vertex2D> loop = polygon.loops.get(i).vertices;
            ArrayList<_DelaunayMeshVertexBase2> handles = new ArrayList<>();
            for (int j = 0; j < loop.size(); ++j) {
                handles.add(arrangement.insert(new Vector2Dd(loop.get(j).x, loop.get(j).y)));
            }
            for (int j = 0; j < handles.size(); ++j) {
                _DelaunayMeshVertexBase2 next = handles.get((j + 1) % handles.size());
                if (handles.get(j) != next) {
                    arrangement.insertConstraint(handles.get(j), next);
                }
            }
        }
    }

    /**
    An edge covered by an even number of contour edges does not separate the
    interior from the exterior.
    */
    private static boolean isBoundary(
        _ConstrainedTriangulationPlus2 arrangement, _HandlePair<_DelaunayMeshFaceBase2, Integer> edge) {
        if (!arrangement.isConstrained(edge)) {
            return false;
        }
        _DelaunayMeshVertexBase2 a = edge.first.vertex(_TriangulationCwCcw2.ccw(edge.second));
        _DelaunayMeshVertexBase2 b = edge.first.vertex(_TriangulationCwCcw2.cw(edge.second));
        return arrangement.numberOfEnclosingConstraints(a, b) % 2 == 1;
    }

    /** Empty if the polygon has no interior. */
    public static ArrayList<_BoundaryEdge> extract(Polygon2D polygon) {
        ArrayList<_BoundaryEdge> boundary = new ArrayList<>();
        _ConstrainedTriangulationPlus2 arrangement = new _ConstrainedTriangulationPlus2();
        insertContours(polygon, arrangement);
        if (arrangement.dimension() < 2) {
            return boundary;
        }
        for (_HandlePair<_DelaunayMeshFaceBase2, Integer> edge : arrangement.finiteEdges()) {
            if (isBoundary(arrangement, edge)) {
                boundary.add(
                    new _BoundaryEdge(edge.first.vertex(_TriangulationCwCcw2.ccw(edge.second)).point(),
                        edge.first.vertex(_TriangulationCwCcw2.cw(edge.second)).point()));
            }
        }
        return boundary;
    }
}
