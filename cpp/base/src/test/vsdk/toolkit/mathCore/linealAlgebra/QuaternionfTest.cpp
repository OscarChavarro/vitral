#include <memory>
#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaternionf.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"

TEST(QuaternionfTest, RotationAndConjugate) {
    // 1. Arrange
    float half90 = (float)M_PI / 4.0f;
    Quaternionf q(Vector3Df(0.0f, 0.0f, std::sin(half90)), std::cos(half90));

    // Action
    const Vector3Df rotate = q.rotate(Vector3Df(1,0,0));
    const Vector3Df direction = q.conjugated().direction();
    const Vector3Df product = q.direction().multiply(-1.0f);

    // Assert
    EXPECT_TRUE(rotate.epsilonEquals(Vector3Df(0,1,0), 1e-4f));
    EXPECT_TRUE(direction.epsilonEquals(product, 1e-5f));
}

const float EPS = 1.0e-5f;

TEST(QuaternionfTest, given_copyFactory_when_copyingQuaternion_then_itKeepsValues) {
    // 1. Arrange
    Quaternionf source = Quaternionf(Vector3Df(1.0f, 2.0f, 3.0f), 4.0f);

    // Action
    Quaternionf copy = Quaternionf::copyOf(source);
    Vector3Df copyDirection = copy.direction();
    Vector3Df sourceDirection = source.direction();
    float copyMagnitude = copy.magnitude();
    float sourceMagnitude = source.magnitude();

    // Assert

    EXPECT_TRUE(copyDirection.epsilonEquals(sourceDirection, EPS));
    EXPECT_EQ(copyMagnitude, sourceMagnitude);
}

TEST(QuaternionfTest, given_unitQuaternions_when_rotatingVector_then_matchesExpected) {
    float half90 = (float) (M_PI / 4.0);
    Quaternionf rotZ90 = Quaternionf(Vector3Df(0.0f, 0.0f, (float) std::sin(half90)), (float) std::cos(half90));
    Quaternionf identity = Quaternionf(Vector3Df(0.0f, 0.0f, 0.0f), 1.0f);
    struct Case {
        Quaternionf q;
        Vector3Df input;
        Vector3Df expected;
    };
    const Case cases[] = {
        {rotZ90, Vector3Df(1.0f, 0.0f, 0.0f), Vector3Df(0.0f, 1.0f, 0.0f)},
        {identity, Vector3Df(2.0f, -1.0f, 0.5f), Vector3Df(2.0f, -1.0f, 0.5f)}};
    for ( const Case &testCase : cases ) {
        const Quaternionf q = testCase.q;
        const Vector3Df input = testCase.input;
        const Vector3Df expected = testCase.expected;
        // Action
        Vector3Df rotated = q.rotate(input);

        // Assert
        EXPECT_TRUE(rotated.epsilonEquals(expected, 1.0e-4f));
    }
}

TEST(QuaternionfTest, given_nonZeroQuaternion_when_normalizingAndConjugating_then_normAndSignAreConsistent) {
    // 1. Arrange
    Quaternionf q = Quaternionf(Vector3Df(0.0f, 3.0f, 4.0f), 12.0f);

    // Action
    Quaternionf normalized = q.normalized();
    Quaternionf conjugated = q.conjugated();
    Vector3Df conjugatedDirection = conjugated.direction();
    Vector3Df qDirection = q.direction();
    float conjugatedMagnitude = conjugated.magnitude();
    float qMagnitude = q.magnitude();

    // Assert
    EXPECT_NEAR(normalized.length(), 1.0f, EPS);
    EXPECT_TRUE(conjugatedDirection.epsilonEquals(qDirection.multiply(-1.0f), EPS));
    EXPECT_EQ(conjugatedMagnitude, qMagnitude);
}

TEST(QuaternionfTest, given_zeroQuaternion_when_normalized_then_itReturnsSameInstanceState) {
    // 1. Arrange
    Quaternionf q = Quaternionf(Vector3Df(0.0f, 0.0f, 0.0f), 0.0f);

    // Action
    Quaternionf normalized = q.normalized();

    // Assert
    EXPECT_TRUE(normalized.epsilonEquals(q, 0.0f));
}

TEST(QuaternionfTest, given_closeQuaternions_when_epsilonEquals_then_itDependsOnTolerance) {
    // 1. Arrange
    Quaternionf a = Quaternionf(Vector3Df(0.0f, 0.5f, 0.0f), 0.8660254f);
    Quaternionf b = Quaternionf(Vector3Df(0.0f, 0.5001f, 0.0f), 0.8660254f);

    // Action
    bool isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-3f);
    bool isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-6f);

    // Assert
    EXPECT_TRUE(isFirstWithinTolerance);
    EXPECT_FALSE(isSecondWithinTolerance);

    // Action / Assert
    EXPECT_THROW(a.epsilonEquals(b, -1.0f), java::IllegalArgumentException);
}

TEST(QuaternionfTest, given_quaternion_when_partsAreReplaced_then_theOriginalIsKept) {
    // 1. Arrange
    const Quaternionf zero = Quaternionf();

    // Action
    const Quaternionf identity = zero.withMagnitude(1.0f);
    const Quaternionf pure = zero.withDirection(Vector3Df(1.0f, 2.0f, 3.0f));

    // Assert
    EXPECT_EQ(zero.length(), 0.0f);
    EXPECT_EQ(identity.rotate(Vector3Df(4.0f, 5.0f, 6.0f)), Vector3Df(4.0f, 5.0f, 6.0f));
    EXPECT_EQ(pure.direction(), Vector3Df(1.0f, 2.0f, 3.0f));
    EXPECT_EQ(pure.magnitude(), 0.0f);
}

TEST(QuaternionfTest, given_doubleQuaternion_when_narrowed_then_bothPartsAreRoundedToFloat) {
    // Action
    const Quaternionf narrowed =
        Quaternionf(Quaterniond(Vector3Dd(0.1, 0.2, 0.3), 0.4));

    // Assert
    EXPECT_EQ(narrowed.direction(), Vector3Df(0.1f, 0.2f, 0.3f));
    EXPECT_EQ(narrowed.magnitude(), 0.4f);
}

TEST(QuaternionfTest, given_quaternion_when_epsilonEqualsWithoutTolerance_then_bothPartsCount) {
    // 1. Arrange
    const Quaternionf original = Quaternionf(Vector3Df(1.0f, 2.0f, 3.0f), 4.0f);

    // Action
    const bool matchesItself = original.epsilonEquals(Quaternionf::copyOf(original));

    // Assert
    EXPECT_TRUE(matchesItself);
    EXPECT_FALSE(original.epsilonEquals(original.withMagnitude(4.1f)));
    EXPECT_FALSE(original.epsilonEquals(original.withDirection(Vector3Df(1.0f, 2.0f, 3.1f))));
}

TEST(QuaternionfTest, given_quaternion_when_written_then_bothPartsAreShown) {
    // Action
    const std::unique_ptr<java::String> text(Quaternionf(Vector3Df(1.0f, 2.5f, -3.0f), 4.0f).toString());

    // Assert
    EXPECT_STREQ("<1.00, 2.50, -3.00> / 4.00", text->c_str());
}

TEST(QuaternionfTest, given_axisOfAnyLength_when_rotatingAroundIt_then_itTurnsAsTheMatrix) {
    // 1. Arrange
    const Vector3Df vector(0.3f, -2.0f, 1.5f);
    const Vector3Df axes[] = {Vector3Df(0.0f, 0.0f, 1.0f), Vector3Df(1.0f, -2.0f, 0.5f), Vector3Df(0.01f, 0.02f, 0.0f)};
    const float angles[] = {0.0f, 0.7f, -2.5f, 6.0f};
    for ( const Vector3Df& axis : axes ) {
        for ( const float angle : angles ) {
            // Action
            const Quaternionf turn = Quaternionf::axisRotation(angle, axis);

            // Assert
            EXPECT_NEAR(turn.length(), 1.0f, 1.0e-5f);
            EXPECT_TRUE(turn.rotate(vector).epsilonEquals(Matrix4x4f().axisRotation(angle, axis).multiply(vector), 1.0e-5f));
        }
    }
}

TEST(QuaternionfTest, given_axisWithoutLength_when_rotatingAroundIt_then_nothingTurns) {
    // Action
    const Quaternionf turn = Quaternionf::axisRotation(0.7f, Vector3Df());

    // Assert
    EXPECT_EQ(turn.direction(), Vector3Df());
    EXPECT_EQ(turn.magnitude(), 1.0f);
}

TEST(QuaternionfTest, given_eulerAngles_when_rotating_then_itTurnsAsTheMatrix) {
    // 1. Arrange
    const float angles[] = {-3.0f, -1.2f, 0.0f, 0.4f, 2.0f};
    const Vector3Df vector(0.3f, -2.0f, 1.5f);
    for ( const float yaw : angles ) {
        for ( const float pitch : angles ) {
            for ( const float roll : angles ) {
                // Action
                const Quaternionf turn = Quaternionf::eulerAnglesRotation(yaw, pitch, roll);

                // Assert
                EXPECT_NEAR(turn.length(), 1.0f, 1.0e-5f);
                EXPECT_TRUE(turn.rotate(vector).epsilonEquals(
                    Matrix4x4f().eulerAnglesRotation(yaw, pitch, roll).multiply(vector), 1.0e-5f));
            }
        }
    }
}

TEST(QuaternionfTest, given_turnsAroundTheAxes_when_multiplied_then_theyAreTheEulerAngles) {
    // 1. Arrange
    const Quaternionf yaw = Quaternionf::axisRotation(0.4f, Vector3Df(0.0f, 0.0f, 1.0f));
    const Quaternionf pitch = Quaternionf::axisRotation(-1.2f, Vector3Df(0.0f, -1.0f, 0.0f));
    const Quaternionf roll = Quaternionf::axisRotation(2.0f, Vector3Df(1.0f, 0.0f, 0.0f));

    // Action
    const Quaternionf product = yaw.multiply(pitch.multiply(roll));

    // Assert
    EXPECT_TRUE(product.epsilonEquals(Quaternionf::eulerAnglesRotation(0.4f, -1.2f, 2.0f), 1.0e-5f));
}

TEST(QuaternionfTest, given_twoTurns_when_multiplied_then_theSecondOneIsDoneFirst) {
    // 1. Arrange
    const Quaternionf first = Quaternionf::axisRotation(0.7f, Vector3Df(1.0f, 2.0f, 3.0f));
    const Quaternionf second = Quaternionf::axisRotation(-1.1f, Vector3Df(-2.0f, 0.5f, 1.0f));
    const Vector3Df vector(0.3f, -2.0f, 1.5f);

    // Action
    const Vector3Df turned = second.multiply(first).rotate(vector);

    // Assert
    EXPECT_TRUE(turned.epsilonEquals(second.rotate(first.rotate(vector)), 1.0e-5f));
    EXPECT_FALSE(turned.epsilonEquals(first.multiply(second).rotate(vector), 0.1f));
    EXPECT_TRUE(first.multiply(first.conjugated()).epsilonEquals(Quaternionf(Vector3Df(), 1.0f), 1.0e-5f));
}
