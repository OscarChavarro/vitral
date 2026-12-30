package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/QuadricRayExpansionTest.cpp`;
each test method has the name of its cpp test.
*/
class QuadricRayExpansionTest
{
    @Test
    void ExpansionMatchesQuadricAlongRay()
    {
        // 1. Arrange
        final QuadricSurface quadric = new QuadricSurface(new Vector3Dd(1.5, -0.75, 2.0), new Vector3Dd(0.5, -1.25, 0.375),
            new Vector3Dd(-0.25, 1.0, 0.625), -3.0);
        // new Q(origin) < 0 and a > 0, so the ray crosses the surface twice.
        final Vector3Dd origin = new Vector3Dd(0.25, -0.125, 0.5);
        final Vector3Dd direction = new Vector3Dd(1.0, 0.25, 0.5);
        double[] first = {0};
        double[] second = {0};

        // Action
        final double a = QuadricRayExpansion.squareTerm(quadric, true,
            direction.multiply(direction), QuadricRayExpansion.mixedProducts(direction, direction));
        final double b = QuadricRayExpansion.linearTerm(quadric, origin.multiply(direction), direction,
            QuadricRayExpansion.symmetricMixedProducts(origin, direction));
        final double c = QuadricRayExpansion.constantTerm(quadric,
            QuadricRayExpansion.constantTermWithoutMixed(quadric, origin.multiply(origin), origin),
            QuadricRayExpansion.mixedProducts(origin, origin));
        final double firstValue = quadric.evaluate(origin);
        final boolean solveSucceeded = QuadricSurface.solve(a, b, c, first, second);
        final double thirdValue = quadric.evaluate(origin.add(direction.multiply(first[0])));
        final double fourthValue = quadric.evaluate(origin.add(direction.multiply(second[0])));

        // Assert
        expectNear(c, firstValue, 1e-12);
        for ( int i = -4; i <= 4; i++ ) {
            final double t = 0.75 * i;
            expectNear((a*t + b)*t + c, quadric.evaluate(origin.add(direction.multiply(t))), 1e-11);
        }
        expectGt(a, 0.0);
        expectLt(c, 0.0);
        expectTrue(solveSucceeded);
        expectGt(first[0], 0.0);
        expectLt(second[0], 0.0);
        expectNear(thirdValue, 0.0, 1e-9);
        expectNear(fourthValue, 0.0, 1e-9);
    }

    @Test
    void QuadricWithoutSquareTermsIsLinearAlongRay()
    {
        // 1. Arrange
        final QuadricSurface plane = new QuadricSurface(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 2), -1.0);
        final Vector3Dd origin = new Vector3Dd(0.25, 0.5, -1.5);
        final Vector3Dd direction = new Vector3Dd(0, 0.5, 1);
        double[] first = {0};
        double[] second = {0};

        // Action
        final double a = QuadricRayExpansion.squareTerm(plane, false,
            direction.multiply(direction), QuadricRayExpansion.mixedProducts(direction, direction));
        final double b = QuadricRayExpansion.linearTerm(plane, origin.multiply(direction), direction,
            QuadricRayExpansion.symmetricMixedProducts(origin, direction));
        final double c = QuadricRayExpansion.constantTerm(plane,
            QuadricRayExpansion.constantTermWithoutMixed(plane, origin.multiply(origin), origin),
            QuadricRayExpansion.mixedProducts(origin, origin));
        final boolean solveSucceeded = QuadricSurface.solve(a, b, c, first, second);

        // Assert
        expectEq(a, 0.0);
        expectTrue(solveSucceeded);
        expectDoubleEq(first[0], 2.0);
        expectDoubleEq(second[0], 2.0);
    }
}
