#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

TEST(RayTest, CopiesPreserveUnchangedComponents) {
    // 1. Arrange
    const Ray original = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0), 1);

    // Action
    const Ray atExit = original.withT(2);

    // Assert
    EXPECT_DOUBLE_EQ(2, atExit.getDirection().x());
    EXPECT_DOUBLE_EQ(1, atExit.getOrigin().add(atExit.getDirection().multiply(atExit.getT())).x());
    EXPECT_DOUBLE_EQ(1, original.getT());

    // Action
    const Ray shifted = original.withOrigin(Vector3Dd(-5,0,0));
    const Ray redirected = original.withDirection(Vector3Dd(4,1,0));
    const Ray copied = Ray::copyOf(original);
    const Ray withT = original.withT(-0.0);

    // Assert
    EXPECT_DOUBLE_EQ(2, shifted.getDirection().x());
    EXPECT_DOUBLE_EQ(1, shifted.getT());
    EXPECT_DOUBLE_EQ(4, redirected.getDirection().x());
    EXPECT_DOUBLE_EQ(1, redirected.getDirection().y());
    EXPECT_DOUBLE_EQ(-3, redirected.getOrigin().x());
    EXPECT_DOUBLE_EQ(1, redirected.getT());
    EXPECT_TRUE(copied.equals(original));
    EXPECT_EQ(0, java::Double::compare(withT.getT(), -0.0));
}

TEST(RayTest, ExplicitAffineConstructionPreservesLegacyConstructor) {
    // 1. Arrange
    Ray legacy(Vector3Dd(), Vector3Dd(2,0,0));

    // Action
    Ray affine = Ray::fromAffine(Vector3Dd(), Vector3Dd(2,0,0));

    // Assert
    EXPECT_DOUBLE_EQ(1, legacy.getDirection().x());
    EXPECT_DOUBLE_EQ(2, affine.getDirection().x());
    EXPECT_DOUBLE_EQ(0, affine.getT());
}

TEST(RayTest, given_twoRays_when_hashed_then_equalRaysHaveTheSameCode) {
    // 1. Arrange
    const Ray ray(Vector3Dd(1, 2, 3), Vector3Dd(0, 0, 1), 2.5);
    const Ray same(Vector3Dd(1, 2, 3), Vector3Dd(0, 0, 1), 2.5);
    const Ray longer(Vector3Dd(1, 2, 3), Vector3Dd(0, 0, 1), 3.5);

    // Action
    const int code = ray.hashCode();

    // Assert
    EXPECT_TRUE(ray.equals(same));
    EXPECT_EQ(code, same.hashCode());
    EXPECT_FALSE(ray.equals(longer));
    EXPECT_NE(code, longer.hashCode());
}

TEST(RayTest, given_aRay_when_convertedToString_then_itsPartsAreShown) {
    // 1. Arrange
    const Ray ray(Vector3Dd(1, 2, 3), Vector3Dd(0, 0, 1), 2.5);

    // Action
    const java::String text = ray.toString();

    // Assert
    EXPECT_STREQ("Ray Origin: <1.00, 2.00, 3.00>; Direction: <0.00, 0.00, 1.00> T: 2.50", text.c_str());
}
