#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <math.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/raytracing/SnellRefraction.h"

TEST(SnellRefractionTest, given_normalIncidence_when_refracting_then_directionIsUnchanged) {
    // 1. Arrange
    Vector3Dd out;

    // Action
    const BOOLEAN refracted = SnellRefraction::refract(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, 1), 1.0 / 1.5, &out);

    // Assert
    ASSERT_TRUE(refracted);
    EXPECT_NEAR(0.0, out.x(), 1e-12);
    EXPECT_NEAR(0.0, out.y(), 1e-12);
    EXPECT_NEAR(-1.0, out.z(), 1e-12);
}

TEST(SnellRefractionTest, given_obliqueRayIntoGlass_when_refracting_then_snellLawHolds) {
    // 1. Arrange
    double s = sqrt(0.5);
    // Incoming ray travels along (1, 0, -1); it comes from air into glass.
    Vector3Dd out;

    // Action
    const BOOLEAN refracted = SnellRefraction::refract(Vector3Dd(-s, 0, s), Vector3Dd(0, 0, 1), 1.0 / 1.5, &out);

    // Assert
    ASSERT_TRUE(refracted);
    EXPECT_NEAR(1.0, out.length(), 1e-12);
    // n1 sin(theta1) == n2 sin(theta2)
    EXPECT_NEAR(1.0 * s, 1.5 * out.x(), 1e-12);
    EXPECT_LT(out.z(), 0.0);
}

TEST(SnellRefractionTest, given_rayBeyondCriticalAngle_when_refracting_then_totalInternalReflection) {
    // 1. Arrange
    // Glass to air (eta 1.5): the critical angle is about 41.8 degrees.
    double angle = 60.0 * M_PI / 180.0;
    Vector3Dd towardViewer(-sin(angle), 0, cos(angle));
    Vector3Dd out(7, 7, 7);

    // Action
    Vector3Dd mirror = SnellRefraction::reflect(towardViewer, Vector3Dd(0, 0, 1));
    const BOOLEAN refracted = SnellRefraction::refract(towardViewer, Vector3Dd(0, 0, 1), 1.5, &out);

    // Assert
    EXPECT_FALSE(refracted);
    EXPECT_DOUBLE_EQ(7.0, out.x());
    EXPECT_NEAR(sin(angle), mirror.x(), 1e-12);
    EXPECT_NEAR(cos(angle), mirror.z(), 1e-12);
}

VITRAL_TEST_MAIN()
