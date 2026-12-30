package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/** Edge that separates the interior of a polygon from its exterior. */
public class _BoundaryEdge {
    private final Vector2Dd start;
    private final Vector2Dd end;

    public _BoundaryEdge(Vector2Dd start, Vector2Dd end) {
        this.start = start;
        this.end = end;
    }

    public Vector2Dd getStart() {
        return start;
    }

    public Vector2Dd getEnd() {
        return end;
    }
}
