package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
Part of a constraint segment between two consecutive vertices of the arrangement of the
polygon and its constraints, inside of the polygon or on its boundary.
*/
public class _ConstraintPiece {
    private final Vector2Dd start;
    private final Vector2Dd end;
    private final int segment;
    private final boolean onBoundary;

    public _ConstraintPiece(Vector2Dd start, Vector2Dd end, int segment, boolean onBoundary) {
        this.start = start;
        this.end = end;
        this.segment = segment;
        this.onBoundary = onBoundary;
    }

    public Vector2Dd getStart() {
        return start;
    }

    public Vector2Dd getEnd() {
        return end;
    }

    /** The lowest of the segments that cover it. */
    public int getSegment() {
        return segment;
    }

    public boolean isOnBoundary() {
        return onBoundary;
    }
}
