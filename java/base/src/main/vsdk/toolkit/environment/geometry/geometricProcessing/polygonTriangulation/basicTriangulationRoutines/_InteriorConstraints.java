package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
Edges and vertices that a mesh must have inside of its domain, besides its boundary: the parts
of the constraint segments that are not on the boundary, and the constraint points.
*/
public class _InteriorConstraints {
    private final ArrayList<_BoundaryEdge> edges;
    private final ArrayList<Vector2Dd> points;

    /** Without constraints. */
    public _InteriorConstraints() {
        this(new ArrayList<>(), new ArrayList<>());
    }

    public _InteriorConstraints(ArrayList<_BoundaryEdge> edges, ArrayList<Vector2Dd> points) {
        this.edges = new ArrayList<>(edges);
        this.points = new ArrayList<>(points);
    }

    public ArrayList<_BoundaryEdge> getEdges() {
        return edges;
    }

    public ArrayList<Vector2Dd> getPoints() {
        return points;
    }

    public boolean isEmpty() {
        return edges.isEmpty() && points.isEmpty();
    }
}
