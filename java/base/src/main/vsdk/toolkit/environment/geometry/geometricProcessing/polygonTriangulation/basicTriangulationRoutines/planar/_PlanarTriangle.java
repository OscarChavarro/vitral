package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/** Triangle of the plane, with its three corners in order. */
public class _PlanarTriangle {
    private final Vector2Dd[] corners;

    public _PlanarTriangle(Vector2Dd p, Vector2Dd q, Vector2Dd r) {
        corners = new Vector2Dd[] {p, q, r};
    }

    /** The orientation matters, but not the corner the triangle starts with. */
    public boolean equals(_PlanarTriangle other) {
        for (int i = 0; i < 3; ++i) {
            if (_PlanarPredicates.areEqual(corners[0], other.corners[i])) {
                return _PlanarPredicates.areEqual(corners[1], other.corners[(i + 1) % 3]) &&
                    _PlanarPredicates.areEqual(corners[2], other.corners[(i + 2) % 3]);
            }
        }
        return false;
    }

    /// BORROW (return): attribute `corners`.
    public Vector2Dd[] getCorners() {
        return corners;
    }
}
