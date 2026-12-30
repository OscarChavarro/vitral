package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

import java.util.ArrayList;
import java.util.TreeMap;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.TriangulationConstraints;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
What the methods based on a constrained Delaunay triangulation have in common.
They support any polygon: its interior is defined by the even-odd rule, so holes,
islands and contours that cross or overlap are allowed. Vertices are added where
contours cross. The classification of holes of Polygon2D is not used. All the
constraints are supported.
*/
public abstract class _ConstrainedMeshTriangulator implements PolygonTriangulator {
    /**
    Triangulates the region enclosed by the boundary, which is not empty, with the
    interior constraints, and marks its faces as being in the domain. The mesh is new.
    */
    protected abstract void buildMesh(
        ArrayList<_BoundaryEdge> boundary, _InteriorConstraints interior, _ConstrainedMesh mesh);

    private static PolygonTriangulation exportInterior(Polygon2D polygon, _ConstrainedMesh mesh) {
        PolygonTriangulation result = new PolygonTriangulation(polygon);
        // Vertices with the same position share the index of the first one.
        TreeMap<_PlanarPointKey, Integer> indices = new TreeMap<>();
        for (int i = 0; i < result.getVertexCount(); ++i) {
            Vector2Dd vertex = result.getVertex(i);
            indices.putIfAbsent(new _PlanarPointKey(vertex.x(), vertex.y()), i);
        }

        for (_DelaunayMeshFaceBase2 face : mesh.finiteFaceHandles()) {
            if (!face.isInDomain()) {
                continue;
            }
            int[] triangle = new int[3];
            for (int i = 0; i < 3; ++i) {
                Vector2Dd point = face.vertex(i).point();
                int nextIndex = result.getVertexCount();
                Integer index = indices.putIfAbsent(new _PlanarPointKey(point.x(), point.y()), nextIndex);
                triangle[i] = index == null ? nextIndex : index;
                if (triangle[i] == nextIndex) {
                    result.addVertex(point);
                }
            }
            result.addTriangle(triangle[0], triangle[1], triangle[2]);
        }
        return result;
    }

    @Override
    public PolygonTriangulation triangulate(Polygon2D polygon) {
        ArrayList<_BoundaryEdge> boundary = _BoundaryExtractor.extract(polygon);
        _ConstrainedMesh mesh = new _ConstrainedMesh();
        if (!boundary.isEmpty()) {
            buildMesh(boundary, new _InteriorConstraints(), mesh);
        }
        PolygonTriangulation result = exportInterior(polygon, mesh);
        _TriangulationBuilder.markEdges(result, new ArrayList<>());
        return result;
    }

    @Override
    public PolygonTriangulation triangulate(Polygon2D polygon, TriangulationConstraints constraints) {
        if (constraints.isEmpty()) {
            return triangulate(polygon);
        }
        _ConstraintArrangement arrangement = new _ConstraintArrangement(polygon, constraints);
        _ConstrainedMesh mesh = new _ConstrainedMesh();
        if (!arrangement.getBoundary().isEmpty()) {
            buildMesh(arrangement.getBoundary(), arrangement.getInteriorConstraints(), mesh);
        }
        _TriangulationBuilder builder = new _TriangulationBuilder(polygon, constraints, arrangement);
        for (_DelaunayMeshFaceBase2 face : mesh.finiteFaceHandles()) {
            if (face.isInDomain()) {
                // The edge from the corner i is the one in front of the corner i + 2
                int constrainedEdges = 0;
                for (int i = 0; i < 3; ++i) {
                    if (face.isConstrained((i + 2) % 3)) {
                        constrainedEdges |= 1 << i;
                    }
                }
                builder.addTriangle(face.vertex(0).point(), face.vertex(1).point(), face.vertex(2).point(),
                    constrainedEdges);
            }
        }
        return builder.build(arrangement.getPieces());
    }
}
