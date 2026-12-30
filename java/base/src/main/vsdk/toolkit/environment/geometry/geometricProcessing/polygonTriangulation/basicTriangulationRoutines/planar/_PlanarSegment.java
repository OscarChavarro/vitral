package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/** Segment of the plane, oriented from its source to its target. */
public class _PlanarSegment {
    private final Vector2Dd source;
    private final Vector2Dd target;

    public _PlanarSegment(Vector2Dd sourcePoint, Vector2Dd targetPoint) {
        source = sourcePoint;
        target = targetPoint;
    }

    /** The orientation matters. */
    public boolean equals(_PlanarSegment other) {
        return _PlanarPredicates.areEqual(source, other.source) &&
            _PlanarPredicates.areEqual(target, other.target);
    }

    public Vector2Dd getSource() {
        return source;
    }

    public Vector2Dd getTarget() {
        return target;
    }
}
