package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
The clipping of a convex polygon in space by a plane, with and without tolerance.
*/
class ReentrantPolygonClipperTest {
    private static final double TOLERANCE = 1.0e-12;

    private static ArrayList<Vector3Dd> square() {
        ArrayList<Vector3Dd> polygon = new ArrayList<>();
        polygon.add(new Vector3Dd(0, 0, 0));
        polygon.add(new Vector3Dd(2, 0, 0));
        polygon.add(new Vector3Dd(2, 2, 0));
        polygon.add(new Vector3Dd(0, 2, 0));
        return polygon;
    }

    private static ArrayList<Vector3Dd> needle() {
        ArrayList<Vector3Dd> polygon = new ArrayList<>();
        polygon.add(new Vector3Dd(0, 0, 0));
        polygon.add(new Vector3Dd(2, 0, 0));
        polygon.add(new Vector3Dd(1, 0.0005, 0));
        return polygon;
    }

    private static double areaOf(ArrayList<Vector3Dd> polygon) {
        Vector3Dd doubleArea = new Vector3Dd();
        for ( int i = 1; i + 1 < polygon.size(); i++ ) {
            doubleArea = doubleArea.add(polygon.get(i).subtract(polygon.get(0))
                .crossProduct(polygon.get(i + 1).subtract(polygon.get(0))));
        }
        return doubleArea.length()/2;
    }

    @Test
    void aPlaneThatCrossesTheSquareCutsIt() {
        // Arrange: A square of side 2 over z = 0, and the half-space x <= 0.5
        // Act
        final ArrayList<Vector3Dd> part =
            ReentrantPolygonClipper.clipToHalfSpace(square(), new Vector3Dd(1, 0, 0), 0.5, 1e-06);

        // Assert
        expectEq(4, part.size());
        expectNear(1.0, areaOf(part), 1e-9);
    }

    @Test
    void aPlaneAcrossACornerAddsACorner() {
        // Arrange: The half-space x + y <= 3 takes a triangle of legs 1
        final double component = Math.sqrt(0.5);

        // Act
        final ArrayList<Vector3Dd> part =
            ReentrantPolygonClipper.clipToHalfSpace(square(), new Vector3Dd(component, component, 0), 3*component, 1e-06);

        // Assert
        expectEq(5, part.size());
        expectNear(3.5, areaOf(part), 1e-9);
    }

    @Test
    void aPlaneThatOnlyTouchesTheSquareDoesNotCutIt() {
        // Arrange: x <= 2 has one side of the square on its border
        // Act
        final ArrayList<Vector3Dd> part =
            ReentrantPolygonClipper.clipToHalfSpace(square(), new Vector3Dd(1, 0, 0), 2.0, 1e-06);

        // Assert
        expectEq(4, part.size());
        expectNear(4.0, areaOf(part), 1e-9);
    }

    @Test
    void aSideNearerThanTheToleranceIsOnThePlane() {
        // Arrange: x <= 1.9999, with a tolerance of 0.001
        // Act
        final ArrayList<Vector3Dd> part =
            ReentrantPolygonClipper.clipToHalfSpace(square(), new Vector3Dd(1, 0, 0), 1.9999, 0.001);

        // Assert
        expectEq(4, part.size());
        expectNear(4.0, areaOf(part), 1e-9);
    }

    @Test
    void aSquareOutOfTheHalfSpaceIsEmpty() {
        // Arrange: x <= -1
        // Act
        final ArrayList<Vector3Dd> part =
            ReentrantPolygonClipper.clipToHalfSpace(square(), new Vector3Dd(1, 0, 0), -1.0, 1e-06);

        // Assert
        expectEq(0, part.size());
        expectNear(0.0, areaOf(part), 1e-9);
    }

    @Test
    void aSquareThatOnlyTouchesTheHalfSpaceIsEmpty() {
        // Arrange: x <= 0 leaves one side of the square, without area
        // Act
        final ArrayList<Vector3Dd> part =
            ReentrantPolygonClipper.clipToHalfSpace(square(), new Vector3Dd(1, 0, 0), 0.0, 1e-06);

        // Assert
        expectEq(0, part.size());
        expectNear(0.0, areaOf(part), 1e-9);
    }

    @Test
    void aPartThinnerThanTheToleranceIsEmpty() {
        // Arrange: A long triangle whose height is less than the tolerance
        // Act
        final ArrayList<Vector3Dd> part =
            ReentrantPolygonClipper.clipToHalfSpace(needle(), new Vector3Dd(1, 0, 0), 10.0, 0.001);

        // Assert
        expectEq(0, part.size());
        expectNear(0.0, areaOf(part), 1e-9);
    }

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
        ReentrantPolygonClipper.clipByPlane(polygon, new Vector3Dd(0, 0, 1), 0.0, 0.5, clipped);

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
        ReentrantPolygonClipper.clipByPlane(polygon, new Vector3Dd(0, 0, 1), 0.0, 0.0, clipped);

        // Assert
        expectEq(0, clipped.size());
    }
}
