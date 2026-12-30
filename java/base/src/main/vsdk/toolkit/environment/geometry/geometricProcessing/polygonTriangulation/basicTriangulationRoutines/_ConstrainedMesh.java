package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._ConstrainedDelaunayTriangulation2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._MarkDomainInTriangulation;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarConstructions;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarTriangle;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandleMap;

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
            Vector2Dd a = boundary.get(edge).getStart();
            Vector2Dd b = boundary.get(edge).getEnd();
            int pieces = 1;
            if (edgeLength > 0.0) {
                double length = Math.sqrt(_PlanarConstructions.squaredDistance(a, b));
                pieces = Math.max(1, (int) Math.round(length / edgeLength));
            }
            _DelaunayMeshVertexBase2 previous = mesh.insert(a);
            for (int i = 1; i <= pieces; ++i) {
                double t = (double) i / pieces;
                Vector2Dd point = i == pieces ? new Vector2Dd(b) :
                                                new Vector2Dd(a.x() + t * (b.x() - a.x()), a.y() + t * (b.y() - a.y()));
                _DelaunayMeshVertexBase2 current = mesh.insert(point);
                if (current != previous) {
                    mesh.insertConstraint(previous, current);
                }
                previous = current;
            }
        }
    }

    /** Inserts the edges as constraints, divided as `insertBoundary` does, and the points as vertices. */
    public static void insertInteriorConstraints(
        _InteriorConstraints interior, double edgeLength, _ConstrainedMesh mesh) {
        insertBoundary(interior.getEdges(), edgeLength, mesh);
        for (int i = 0; i < interior.getPoints().size(); ++i) {
            mesh.insert(interior.getPoints().get(i));
        }
    }

    /** Even-odd rule, with the crossings of a horizontal ray to the right of the point. */
    private static boolean isInside(ArrayList<_BoundaryEdge> boundary, Vector2Dd point) {
        boolean inside = false;
        for (int i = 0; i < boundary.size(); ++i) {
            Vector2Dd a = boundary.get(i).getStart();
            Vector2Dd b = boundary.get(i).getEnd();
            if ((a.y() > point.y()) != (b.y() > point.y())) {
                int side = _PlanarPredicates.orientation(a, b, point);
                if ((b.y() > a.y() && side > 0) || (b.y() < a.y() && side < 0)) {
                    inside = !inside;
                }
            }
        }
        return inside;
    }

    private static void markRegionsInDomain(ArrayList<_BoundaryEdge> boundary, _ConstrainedMesh mesh) {
        for (_DelaunayMeshFaceBase2 face : mesh.allFaceHandles()) {
            face.setInDomain(false);
        }
        _HandleMap<_DelaunayMeshFaceBase2, Boolean> visited = new _HandleMap<>(() -> false);
        for (_DelaunayMeshFaceBase2 start : mesh.finiteFaceHandles()) {
            if (visited.get(start)) {
                continue;
            }
            visited.set(start, true);
            ArrayList<_DelaunayMeshFaceBase2> region = new ArrayList<>();
            ArrayList<_DelaunayMeshFaceBase2> pending = new ArrayList<>();
            pending.add(start);
            boolean isUnbounded = false;
            _DelaunayMeshFaceBase2 largest = start;
            while (!pending.isEmpty()) {
                _DelaunayMeshFaceBase2 face = pending.get(pending.size() - 1);
                pending.remove(pending.size() - 1);
                region.add(face);
                if (signedArea(mesh, face) > signedArea(mesh, largest)) {
                    largest = face;
                }
                for (int i = 0; i < 3; ++i) {
                    _DelaunayMeshFaceBase2 neighbor = face.neighbor(i);
                    if (face.isConstrained(i)) {
                        continue;
                    }
                    if (mesh.isInfinite(neighbor)) {
                        isUnbounded = true;
                    }
                    else if (!visited.get(neighbor)) {
                        visited.set(neighbor, true);
                        pending.add(neighbor);
                    }
                }
            }
            if (isUnbounded || !isInside(boundary, _PlanarConstructions.centroid(largest.vertex(0).point(),
                    largest.vertex(1).point(), largest.vertex(2).point()))) {
                continue;
            }
            for (int i = 0; i < region.size(); ++i) {
                region.get(i).setInDomain(true);
            }
        }
    }

    /**
    Marks the faces of the region enclosed by the boundary as being in the domain. Without interior
    constraints every constrained edge is on the boundary, and the even-odd rule decides. With them,
    the faces are grouped in regions separated by constrained edges, and a point of each region is
    tested against the boundary.
    */
    public static void markDomain(
        ArrayList<_BoundaryEdge> boundary, _InteriorConstraints interior, _ConstrainedMesh mesh) {
        if (interior.isEmpty()) {
            _MarkDomainInTriangulation.markDomainInTriangulation(mesh);
        }
        else {
            markRegionsInDomain(boundary, mesh);
        }
    }

    public static double signedArea(_ConstrainedMesh mesh, _DelaunayMeshFaceBase2 face) {
        _PlanarTriangle triangle = mesh.triangle(face);
        return _PlanarConstructions.signedArea(triangle.getCorners()[0], triangle.getCorners()[1], triangle.getCorners()[2]);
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
