package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.reconstruction;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
The quadratic interpolation of the local mesh reproduces quadratic functions.
*/
class QuadraticTriangleTest {
    private static double quadratic(final Vector2Dd p) {
        return 5.0 + 0.5 * p.x() - 0.25 * p.y() + 0.3 * p.x() * p.x() + 0.7 * p.x() * p.y() - 0.2 * p.y() * p.y();
    }

    @Test
    void aQuadraticFunctionIsReproduced() {
        // Arrange
        final Vector2Dd[] corner = {new Vector2Dd(1, 1), new Vector2Dd(3, 1.5), new Vector2Dd(1.5, 4)};
        ColorRgb[] values = new ColorRgb[6];
        for ( int i = 0; i < 3; i++ ) {
            final double vertex = quadratic(corner[i]);
            final double middle = quadratic(corner[i].add(corner[(i + 1) % 3]).multiply(0.5));
            values[i] = new ColorRgb(vertex, 2.0 * vertex, 1.0);
            values[3 + i] = new ColorRgb(middle, 2.0 * middle, 1.0);
        }
        final QuadraticTriangle triangle = new QuadraticTriangle(corner[0], corner[1], corner[2], values);

        for ( int i = 0; i <= 4; i++ ) {
            for ( int j = 0; i + j <= 4; j++ ) {
                // Act
                final double u = 0.25 * i;
                final double v = 0.25 * j;
                final Vector2Dd p = corner[0].multiply(1.0 - u - v).add(corner[1].multiply(u)).add(corner[2].multiply(v));
                double[] lambda = new double[3];
                final double smallest = triangle.barycentric(p, lambda);
                final ColorRgb value = triangle.valueAt(lambda);

                // Assert: the constant component is the partition of unity
                expectNear(u, lambda[1], 1.0e-12);
                expectNear(v, lambda[2], 1.0e-12);
                expectGe(smallest, -1.0e-12);
                expectNear(quadratic(p), value.getR(), 1.0e-12);
                expectNear(2.0 * quadratic(p), value.getG(), 1.0e-12);
                expectNear(1.0, value.getB(), 1.0e-12);
            }
        }
        double[] outside = new double[3];
        expectLt(triangle.barycentric(new Vector2Dd(9, 9), outside), 0.0);
        expectDoubleEq(3.0, triangle.getVertex(1).x());
    }

    @Test
    void theRadianceIsNeverNegative() {
        // Arrange: only a vertex value: at a quarter of it the parabola is -1/8
        ColorRgb[] values = new ColorRgb[6];
        for ( int i = 0; i < 6; i++ ) {
            values[i] = new ColorRgb(0, 0, 0);
        }
        values[0] = new ColorRgb(1, 1, 1);
        final QuadraticTriangle triangle = new QuadraticTriangle(new Vector2Dd(0, 0), new Vector2Dd(1, 0), new Vector2Dd(0, 1), values);
        final double[] lambda = {0.25, 0.5, 0.25};
        final double[] vertex = {1.0, 0.0, 0.0};

        // Act / Assert
        expectDoubleEq(0.0, triangle.valueAt(lambda).getR());
        expectDoubleEq(0.0, triangle.valueAt(lambda).getG());
        expectDoubleEq(0.0, triangle.valueAt(lambda).getB());
        expectDoubleEq(1.0, triangle.valueAt(vertex).getR());
    }

    @Test
    void aTriangleWithoutAreaHoldsNoPoint() {
        // Arrange
        ColorRgb[] values = new ColorRgb[6];
        for ( int i = 0; i < 6; i++ ) {
            values[i] = new ColorRgb(1, 1, 1);
        }
        final QuadraticTriangle triangle = new QuadraticTriangle(new Vector2Dd(0, 0), new Vector2Dd(1, 0), new Vector2Dd(2, 0), values);
        double[] lambda = new double[3];

        // Act / Assert
        expectLt(triangle.barycentric(new Vector2Dd(1, 0), lambda), 0.0);
        expectNear(1.0, lambda[0] + lambda[1] + lambda[2], 1.0e-15);
    }
}
