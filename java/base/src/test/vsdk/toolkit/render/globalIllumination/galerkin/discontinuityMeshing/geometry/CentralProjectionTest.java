package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
The clipping of a polygon by a half space and the central projection onto a
plane of the discontinuity location.
*/
class CentralProjectionTest {
    private static final double TOLERANCE = 1.0e-12;

    @Test
    void clipByPlaneKeepsThePartAboveTheDistance() {
        // Arrange: a vertical square of side 2 and the plane z = 0, 0.5 above it
        ArrayList<Vector3Dd> polygon = new ArrayList<>();
        polygon.add(new Vector3Dd(0, 5, -1));
        polygon.add(new Vector3Dd(2, 5, -1));
        polygon.add(new Vector3Dd(2, 5, 1));
        polygon.add(new Vector3Dd(0, 5, 1));
        ArrayList<Vector3Dd> clipped = new ArrayList<>();
        clipped.add(new Vector3Dd(9, 9, 9));

        // Act
        CentralProjection.clipByPlane(polygon, new Vector3Dd(0, 0, 1), 0.0, 0.5, clipped);

        // Assert: a rectangle of 2 x 0.5
        expectEq(4, clipped.size());
        for ( int i = 0; i < 4; i++ ) {
            expectGe(clipped.get(i).z(), 0.5 - TOLERANCE);
            expectNear(5.0, clipped.get(i).y(), TOLERANCE);
        }
        final Vector3Dd side1 = clipped.get(1).subtract(clipped.get(0));
        final Vector3Dd side2 = clipped.get(2).subtract(clipped.get(1));
        expectNear(1.0, side1.crossProduct(side2).length(), TOLERANCE);
    }

    @Test
    void clipByPlaneOfAPolygonBehindIsEmpty() {
        // Arrange
        ArrayList<Vector3Dd> polygon = new ArrayList<>();
        polygon.add(new Vector3Dd(0, 0, -1));
        polygon.add(new Vector3Dd(1, 0, -1));
        polygon.add(new Vector3Dd(0, 1, -2));
        ArrayList<Vector3Dd> clipped = new ArrayList<>();

        // Act
        CentralProjection.clipByPlane(polygon, new Vector3Dd(0, 0, 1), 0.0, 0.0, clipped);

        // Assert
        expectEq(0, clipped.size());
    }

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
