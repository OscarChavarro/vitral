package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
The analytic form factor from a point to a triangle against the closed forms
of the form factors from a differential area to a rectangle.
*/
class PointFormFactorTest {
    /** The form factor of the point to the parallelogram of the corner and edges, by its two triangles */
    private static double toParallelogram(
        final Vector3Dd point, final Vector3Dd normal, final Vector3Dd corner, final Vector3Dd edge1, final Vector3Dd edge2) {
        final Vector3Dd sourceNormal = edge1.crossProduct(edge2).normalized();
        final Vector3Dd opposite = corner.add(edge1).add(edge2);
        final Vector3Dd[] first = {corner, corner.add(edge1), opposite};
        final Vector3Dd[] second = {corner, opposite, corner.add(edge2)};
        return PointFormFactor.toTriangle(point, normal, first, sourceNormal)
            + PointFormFactor.toTriangle(point, normal, second, sourceNormal);
    }

    /** A rectangle a x b parallel to the differential area, at distance c, one corner over it */
    private static double parallelRectangle(double a, double b, double c) {
        final double x = a / c;
        final double y = b / c;
        final double rx = Math.sqrt(1.0 + x * x);
        final double ry = Math.sqrt(1.0 + y * y);
        return (x / rx * Math.atan(y / rx) + y / ry * Math.atan(x / ry)) / (2.0 * Math.PI);
    }

    @Test
    void parallelRectangleAboveTheCorner() {
        // Arrange
        final Vector3Dd up = new Vector3Dd(0, 0, 1);

        // Act
        final double unit = toParallelogram(
            new Vector3Dd(0, 0, 0), up, new Vector3Dd(0, 0, 1), new Vector3Dd(0, 1, 0), new Vector3Dd(1, 0, 0));
        final double wide = toParallelogram(
            new Vector3Dd(5, 6, 7), up, new Vector3Dd(5, 6, 7.5), new Vector3Dd(0, 2, 0), new Vector3Dd(3, 0, 0));

        // Assert
        expectNear(parallelRectangle(1, 1, 1), unit, 1.0e-12);
        expectNear(parallelRectangle(3, 2, 0.5), wide, 1.0e-12);
    }

    @Test
    void perpendicularRectangleIsClippedByTheTangentPlane() {
        // Arrange: a wall of width 2 and height 1.5 at distance 1, one side in front of the point
        final Vector3Dd up = new Vector3Dd(0, 0, 1);
        final double c = 1.0;
        final double height = 1.5;
        final double width = 2.0;
        final double r = Math.sqrt(height * height + c * c);
        final double expected = (Math.atan(width / c) - c / r * Math.atan(width / r)) / (2.0 * Math.PI);

        // Act: the wall over the plane, and one that also goes 4 units under it
        final double above = toParallelogram(
            new Vector3Dd(0, 0, 0), up, new Vector3Dd(1, 0, 0), new Vector3Dd(0, 0, height), new Vector3Dd(0, width, 0));
        final double both = toParallelogram(
            new Vector3Dd(0, 0, 0), up, new Vector3Dd(1, 0, -4), new Vector3Dd(0, 0, 4 + height), new Vector3Dd(0, width, 0));

        // Assert
        expectNear(expected, above, 1.0e-12);
        expectNear(expected, both, 1.0e-12);
    }

    @Test
    void aVeryLargeRectangleFillsTheHemisphere() {
        // Act
        final double all = toParallelogram(
            new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1), new Vector3Dd(-1.0e6, -1.0e6, 1), new Vector3Dd(0, 2.0e6, 0), new Vector3Dd(2.0e6, 0, 0));

        // Assert
        expectNear(1.0, all, 1.0e-5);
    }

    @Test
    void nothingArrivesFromTheBackNorFromUnderTheTangentPlane() {
        // Arrange
        final Vector3Dd up = new Vector3Dd(0, 0, 1);

        // Act: a source that looks away, one under the plane, and a point on the vertices
        final double back = toParallelogram(
            new Vector3Dd(0, 0, 0), up, new Vector3Dd(0, 0, 1), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0));
        final double under = toParallelogram(
            new Vector3Dd(0, 0, 0), up, new Vector3Dd(0, 0, -1), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0));
        final double coplanar = toParallelogram(
            new Vector3Dd(0, 0, 0), up, new Vector3Dd(0, 0, 0), new Vector3Dd(0, 1, 0), new Vector3Dd(1, 0, 0));

        // Assert
        expectDoubleEq(0.0, back);
        expectDoubleEq(0.0, under);
        expectNear(0.0, coplanar, 1.0e-12);
    }
}
