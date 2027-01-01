package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static vsdk.toolkit.GTestAssertions.expectNear;

/**
The central projection onto a plane of the discontinuity location.
*/
class CentralProjectionTest {
    private static final double TOLERANCE = 1.0e-12;

    @Test
    void projectionOfAPointHalfwayDoublesItsOffset() {
        // Arrange: a center at height 2 and a point at height 1, plane z = 0
        // Act
        final Vector3Dd shadow = CentralProjection.project(
            new Vector3Dd(1, 1, 2), new Vector3Dd(1.5, 0.75, 1), new Vector3Dd(0, 0, 1), 0.0);

        // Assert: similar triangles
        expectNear(2.0, shadow.x(), TOLERANCE);
        expectNear(0.5, shadow.y(), TOLERANCE);
        expectNear(0.0, shadow.z(), TOLERANCE);
    }

    @Test
    void projectionOfAPointOnThePlaneIsThePoint() {
        // Act
        final Vector3Dd shadow = CentralProjection.project(
            new Vector3Dd(0, 0, 3), new Vector3Dd(4, 5, 1), new Vector3Dd(0, 0, 1), -1.0);

        // Assert
        expectNear(4.0, shadow.x(), TOLERANCE);
        expectNear(5.0, shadow.y(), TOLERANCE);
        expectNear(1.0, shadow.z(), TOLERANCE);
    }
}
