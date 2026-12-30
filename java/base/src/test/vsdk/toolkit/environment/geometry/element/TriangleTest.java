package vsdk.toolkit.environment.geometry.element;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/element/TriangleTest.cpp`;
each test method has the name of its cpp test.
*/
class TriangleTest
{
    @Test
    void SharedKernelPreservesAffineRayAndBarycentrics()
    {
        // 1. Arrange
        final Vector3Dd a = new Vector3Dd(0,0,0);
        final Vector3Dd b = new Vector3Dd(2,0,0);
        final Vector3Dd c = new Vector3Dd(0,2,0);
        final Ray ray = Ray.fromAffine(new Vector3Dd(0.5,0.5,4), new Vector3Dd(0,0,-2));
        double[] t = {0};
        double[] u = {0};
        double[] v = {0};

        // Action
        final boolean firstHitFound = Triangle.intersectRay(ray, a, b, c, t, u, v);
        Intersection hit= Triangle.doIntersectionWithTriangle(ray, a, b, c);

        // Assert
        expectTrue(firstHitFound);
        expectDoubleEq(2, t[0]);
        expectDoubleEq(0.25, u[0]);
        expectDoubleEq(0.25, v[0]);
        expectNe(null, hit);
        expectDoubleEq(t[0], hit.getT());

        // Action
        final boolean secondHitFound = Triangle.intersectRay(ray, a, c, b, t, u, v);
        final boolean thirdHitFound =
            Triangle.intersectRay(Ray.fromAffine(new Vector3Dd(3,3,1), new Vector3Dd(0,0,-1)),
            a, b, c, t, u, v);
        final boolean fourthHitFound =
            Triangle.intersectRay(Ray.fromAffine(new Vector3Dd(0.5,0.5,1), new Vector3Dd(1,0,0)),
            a, b, c, t, u, v);
        final boolean fifthHitFound = Triangle.intersectRay(ray, a, a, c, t, u, v);

        // Assert
        expectTrue(secondHitFound);
        expectFalse(thirdHitFound);
        expectFalse(fourthHitFound);
        expectFalse(fifthHitFound);
    }

    @Test
    void ProjectedContainmentAndWindingWorkOnEveryAxis()
    {
        // 1. Arrange
        final Vector3Dd first = new Vector3Dd(0,0,0);
        final Vector3Dd[] second = {new Vector3Dd(0,2,0), new Vector3Dd(2,0,0), new Vector3Dd(2,0,0)};
        final Vector3Dd[] third = {new Vector3Dd(0,0,2), new Vector3Dd(0,0,2), new Vector3Dd(0,2,0)};
        final Vector3Dd[] inside = {new Vector3Dd(0,0.5,0.5), new Vector3Dd(0.5,0,0.5), new Vector3Dd(0.5,0.5,0)};
        final Vector3Dd[] outside = {new Vector3Dd(0,2,2), new Vector3Dd(2,0,2), new Vector3Dd(2,2,0)};

        for (int i = 0; i < 3; ++i) {
            for (int reversed = 0; reversed < 2; ++reversed) {
                Vector3Dd a = first, b = reversed != 0 ? third[i] : second[i];
                final Vector3Dd c = reversed != 0 ? second[i] : third[i];
                Vector3Dd[] normal = {new Vector3Dd()};
                double[] distance = {0};

                // Action
                final boolean firstPlaneFound =
                    Triangle.supportingPlane(a, b, c, 1e-9, normal, distance);
                final Triangle.ProjectionAxis axis = Triangle.dominantProjection(normal[0]);
                if (Triangle.requiresProjectionSwap(a, b, c, axis)) {
                    final Vector3Dd temporary = a; a = b; b = temporary;
                }
                final boolean isFirstContained = Triangle.containsProjected(a, b, c, inside[i], axis);
                final boolean isSecondContained = Triangle.containsProjected(a, b, c, outside[i], axis);
                final boolean isThirdContained = Triangle.containsProjected(a, b, c, a, axis);

                // Assert
                expectTrue(firstPlaneFound);
                expectEq(i, axis.ordinal());
                expectTrue(isFirstContained);
                expectFalse(isSecondContained);
                expectTrue(isThirdContained);
            }
        }

        // Action
        Vector3Dd[] normal = {new Vector3Dd()};
        double[] distance = {0};
        final boolean secondPlaneFound =
            Triangle.supportingPlane(first, first, first, 1e-9, normal, distance);
        final boolean thirdPlaneFound =
            Triangle.supportingPlane(first, first, first, 0, normal, distance);

        // Assert
        expectFalse(secondPlaneFound);
        expectFalse(thirdPlaneFound);
    }
}
