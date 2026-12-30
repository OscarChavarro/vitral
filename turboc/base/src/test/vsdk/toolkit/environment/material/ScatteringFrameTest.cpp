#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <math.h>

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/material/PhongTestSupport.h"
#include "vsdk/toolkit/environment/material/ScatteringFrame.h"

TEST(ScatteringFrameTest, IsOrthonormalAndSamplesTheUpperHemisphere) {
    // 1. Arrange
    const Vector3Dd axis = unit(0.3, -0.5, 0.8);

    // Action
    const ScatteringFrame frame(axis);

    // Assert
    EXPECT_NEAR(0.0, scatteringArithmetic::dot(frame.getX(), frame.getZ()), 1e-6);
    EXPECT_NEAR(0.0, scatteringArithmetic::dot(frame.getY(), frame.getZ()), 1e-6);
    EXPECT_NEAR(0.0, scatteringArithmetic::dot(frame.getX(), frame.getY()), 1e-6);
    EXPECT_NEAR(1.0, scatteringArithmetic::dot(frame.getX(), frame.getX()), 1e-6);

    // Action / Assert
    for ( unsigned long i = 0; i < 256; i++ ) {
        double density;
        const Vector3Dd d = frame.sampleCosine((i + 0.5) / 256.0, radicalInverse(i), &density);
        const double cosTheta = scatteringArithmetic::dot(d, axis);
        EXPECT_GE(cosTheta, -1e-6);
        EXPECT_NEAR(cosTheta / M_PI, density, 1e-6);
    }
}

TEST(ScatteringFrameTest, IdealDirections) {
    // 1. Arrange
    const Vector3Dd in = unit(1.0, 0.0, -1.0);
    const Vector3Dd grazing = unit(1.0, 0.0, -0.2);
    BOOLEAN straightReflected = TRUE;
    BOOLEAN grazingReflected = FALSE;

    // Action
    const Vector3Dd mirror = ScatteringFrame::idealReflection(in, UP);
    // Same index on both sides: the ray goes straight on
    const Vector3Dd through = ScatteringFrame::idealRefraction(in, UP, 1.5, 1.5, &straightReflected);
    // Grazing ray from glass to air: total internal reflection
    ScatteringFrame::idealRefraction(grazing, UP, 1.5, 1.0, &grazingReflected);

    // Assert
    EXPECT_NEAR(sqrt(0.5), mirror.x(), 1e-6);
    EXPECT_NEAR(sqrt(0.5), mirror.z(), 1e-6);
    EXPECT_FALSE(straightReflected);
    EXPECT_NEAR(in.x(), through.x(), 1e-6);
    EXPECT_NEAR(in.z(), through.z(), 1e-6);
    EXPECT_TRUE(grazingReflected);
}

VITRAL_TEST_MAIN()
