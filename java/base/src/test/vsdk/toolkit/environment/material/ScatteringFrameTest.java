package vsdk.toolkit.environment.material;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.environment.material.PhongTestSupport.UP;
import static vsdk.toolkit.environment.material.PhongTestSupport.radicalInverse;
import static vsdk.toolkit.environment.material.PhongTestSupport.unit;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/material/ScatteringFrameTest.cpp`;
each test method has the name of its cpp test.
*/
class ScatteringFrameTest
{
    @Test
    void IsOrthonormalAndSamplesTheUpperHemisphere()
    {
        // 1. Arrange
        final Vector3Dd axis = unit(0.3, -0.5, 0.8);

        // Action
        final ScatteringFrame frame = new ScatteringFrame(axis);

        // Assert
        expectNear(0.0, ScatteringArithmetic.dot(frame.getX(), frame.getZ()), 1e-6);
        expectNear(0.0, ScatteringArithmetic.dot(frame.getY(), frame.getZ()), 1e-6);
        expectNear(0.0, ScatteringArithmetic.dot(frame.getX(), frame.getY()), 1e-6);
        expectNear(1.0, ScatteringArithmetic.dot(frame.getX(), frame.getX()), 1e-6);

        for ( int i = 0; i < 256; i++ ) {
            // 1. Arrange
            double[] density = {0.0};

            // Action
            final Vector3Dd d = frame.sampleCosine((i + 0.5) / 256.0, radicalInverse(i), density);

            // Assert
            final double cosTheta = ScatteringArithmetic.dot(d, axis);
            expectGe(cosTheta, -1e-6);
            expectNear(cosTheta / Math.PI, density[0], 1e-6);
        }
    }

    @Test
    void IdealDirections()
    {
        // 1. Arrange
        final Vector3Dd in = unit(1.0, 0.0, -1.0);
        boolean[] totalInternalReflection = {true};
        // Grazing ray from glass to air: total internal reflection
        final Vector3Dd grazing = unit(1.0, 0.0, -0.2);

        // Action
        final Vector3Dd mirror = ScatteringFrame.idealReflection(in, UP);
        // Same index on both sides: the ray goes straight on
        final Vector3Dd through = ScatteringFrame.idealRefraction(in, UP, 1.5, 1.5, totalInternalReflection);

        // Assert
        expectNear(Math.sqrt(0.5), mirror.x(), 1e-6);
        expectNear(Math.sqrt(0.5), mirror.z(), 1e-6);
        expectFalse(totalInternalReflection[0]);
        expectNear(in.x(), through.x(), 1e-6);
        expectNear(in.z(), through.z(), 1e-6);

        // Action
        ScatteringFrame.idealRefraction(grazing, UP, 1.5, 1.0, totalInternalReflection);

        // Assert
        expectTrue(totalInternalReflection[0]);
    }
}
