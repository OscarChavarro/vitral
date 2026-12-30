package vsdk.toolkit.render.raytracing;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/render/raytracing/SnellRefractionTest.cpp`;
each test method has the name of its cpp test.
*/
class SnellRefractionTest
{
    @Test
    void given_normalIncidence_when_refracting_then_directionIsUnchanged()
    {
        // 1. Arrange
        Vector3Dd[] out = {new Vector3Dd()};

        // Action
        boolean refractSucceeded =
            SnellRefraction.refract(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, 1), 1.0 / 1.5, out);

        // Assert
        assertThat(refractSucceeded).isTrue();
        expectNear(0.0, out[0].x(), 1e-12);
        expectNear(0.0, out[0].y(), 1e-12);
        expectNear(-1.0, out[0].z(), 1e-12);
    }

    @Test
    void given_obliqueRayIntoGlass_when_refracting_then_snellLawHolds()
    {
        // 1. Arrange
        double s = Math.sqrt(0.5);
        Vector3Dd[] out = {new Vector3Dd()};

        // Action
        boolean refractSucceeded =
            SnellRefraction.refract(new Vector3Dd(-s, 0, s), new Vector3Dd(0, 0, 1), 1.0 / 1.5, out);

        // Assert
        // Incoming ray travels along (1, 0, -1); it comes from air into glass.
        assertThat(refractSucceeded).isTrue();
        expectNear(1.0, out[0].length(), 1e-12);
        // n1 sin(theta1) == n2 sin(theta2)
        expectNear(1.0 * s, 1.5 * out[0].x(), 1e-12);
        expectLt(out[0].z(), 0.0);
    }

    @Test
    void given_rayBeyondCriticalAngle_when_refracting_then_totalInternalReflection()
    {
        // 1. Arrange
        // Glass to air (eta 1.5): the critical angle is about 41.8 degrees.
        double angle = 60.0 * Math.PI / 180.0;
        Vector3Dd towardViewer = new Vector3Dd(-Math.sin(angle), 0, Math.cos(angle));
        Vector3Dd[] out = {new Vector3Dd(7, 7, 7)};

        // Action
        boolean refractSucceeded =
            SnellRefraction.refract(towardViewer, new Vector3Dd(0, 0, 1), 1.5, out);
        Vector3Dd mirror = SnellRefraction.reflect(towardViewer, new Vector3Dd(0, 0, 1));

        // Assert
        expectFalse(refractSucceeded);
        expectDoubleEq(7.0, out[0].x());
        expectNear(Math.sin(angle), mirror.x(), 1e-12);
        expectNear(Math.cos(angle), mirror.z(), 1e-12);
    }
}
