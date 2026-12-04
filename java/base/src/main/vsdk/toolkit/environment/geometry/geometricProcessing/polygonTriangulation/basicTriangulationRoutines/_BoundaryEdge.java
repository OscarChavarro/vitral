package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;

/** Edge that separates the interior of a polygon from its exterior. */
public class _BoundaryEdge {
    public final Vector2Dd start;
    public final Vector2Dd end;

    public _BoundaryEdge(Vector2Dd start, Vector2Dd end) {
        this.start = start;
        this.end = end;
    }
}
