#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaternionf.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"

static const float EPS = 1.0e-5f;

TEST(QuaternionfTest, RotationAndConjugate) {
    // 1. Arrange
    const float half90 = (float)(M_PI / 4.0);
    const Quaternionf q(Vector3Df(0.0f, 0.0f, (float)sin(half90)), (float)cos(half90));

    // Action
    const Vector3Df rotate = q.rotate(Vector3Df(1.0f, 0.0f, 0.0f));
    const Vector3Df direction = q.conjugated().direction();
    const Vector3Df product = q.direction().multiply(-1.0f);

    // Assert
    EXPECT_TRUE(rotate.epsilonEquals(Vector3Df(0.0f, 1.0f, 0.0f), 1.0e-4f));
    EXPECT_TRUE(direction.epsilonEquals(product, 1.0e-5f));
}

TEST(QuaternionfTest, given_copyFactory_when_copyingQuaternion_then_itKeepsValues) {
    // 1. Arrange
    const Quaternionf source(Vector3Df(1.0f, 2.0f, 3.0f), 4.0f);

    // Action
    const Quaternionf copy = Quaternionf::copyOf(source);

    // Assert
    EXPECT_TRUE(copy.direction().epsilonEquals(source.direction(), EPS));
    EXPECT_EQ(copy.magnitude(), source.magnitude());
}

TEST(QuaternionfTest, given_unitQuaternions_when_rotatingVector_then_matchesExpected) {
    // 1. Arrange
    const float half90 = (float)(M_PI / 4.0);
    const Quaternionf rotations[] = {
        Quaternionf(Vector3Df(0.0f, 0.0f, (float)sin(half90)), (float)cos(half90)),
        Quaternionf(Vector3Df(0.0f, 0.0f, 0.0f), 1.0f)
    };
    const Vector3Df inputs[] = {Vector3Df(1.0f, 0.0f, 0.0f), Vector3Df(2.0f, -1.0f, 0.5f)};
    const Vector3Df expected[] = {Vector3Df(0.0f, 1.0f, 0.0f), Vector3Df(2.0f, -1.0f, 0.5f)};
    int i;

    for ( i = 0; i < 2; i++ ) {
        // Action
        const Vector3Df rotated = rotations[i].rotate(inputs[i]);

        // Assert
        EXPECT_TRUE(rotated.epsilonEquals(expected[i], 1.0e-4f));
    }
}

TEST(QuaternionfTest, given_nonZeroQuaternion_when_normalizingAndConjugating_then_normAndSignAreConsistent) {
    // 1. Arrange
    const Quaternionf q(Vector3Df(0.0f, 3.0f, 4.0f), 12.0f);

    // Action
    const Quaternionf normalized = q.normalized();
    const Quaternionf conjugated = q.conjugated();

    // Assert
    EXPECT_NEAR(normalized.length(), 1.0f, EPS);
    EXPECT_TRUE(conjugated.direction().epsilonEquals(q.direction().multiply(-1.0f), EPS));
    EXPECT_EQ(conjugated.magnitude(), q.magnitude());
}

TEST(QuaternionfTest, given_zeroQuaternion_when_normalized_then_itReturnsSameInstanceState) {
    // 1. Arrange
    const Quaternionf q(Vector3Df(0.0f, 0.0f, 0.0f), 0.0f);

    // Action
    const Quaternionf normalized = q.normalized();

    // Assert
    EXPECT_TRUE(normalized.epsilonEquals(q, 0.0f));
}

TEST(QuaternionfTest, given_closeQuaternions_when_epsilonEquals_then_itDependsOnTolerance) {
    // 1. Arrange
    const Quaternionf a(Vector3Df(0.0f, 0.5f, 0.0f), 0.8660254f);
    const Quaternionf b(Vector3Df(0.0f, 0.5001f, 0.0f), 0.8660254f);

    // Action
    const BOOLEAN isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-3f);
    const BOOLEAN isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-6f);

    // Assert
    EXPECT_TRUE(isFirstWithinTolerance);
    EXPECT_FALSE(isSecondWithinTolerance);

    // Action / Assert
    EXPECT_THROW(a.epsilonEquals(b, -1.0f), IllegalArgumentException);
}

TEST(QuaternionfTest, given_quaternion_when_partsAreReplaced_then_theOriginalIsKept) {
    // 1. Arrange
    const Quaternionf zero;

    // Action
    const Quaternionf identity = zero.withMagnitude(1.0f);
    const Quaternionf pure = zero.withDirection(Vector3Df(1.0f, 2.0f, 3.0f));

    // Assert
    EXPECT_EQ(zero.length(), 0.0f);
    EXPECT_TRUE(identity.rotate(Vector3Df(4.0f, 5.0f, 6.0f)) == Vector3Df(4.0f, 5.0f, 6.0f));
    EXPECT_TRUE(pure.direction() == Vector3Df(1.0f, 2.0f, 3.0f));
    EXPECT_EQ(pure.magnitude(), 0.0f);
}

TEST(QuaternionfTest, given_doubleQuaternion_when_narrowed_then_bothPartsAreRoundedToFloat) {
    // 1. Arrange
    const Quaterniond wide(Vector3Dd(0.1, 0.2, 0.3), 0.4);

    // Action
    const Quaternionf narrowed(wide);

    // Assert
    EXPECT_TRUE(narrowed.direction() == Vector3Df(0.1f, 0.2f, 0.3f));
    EXPECT_EQ(narrowed.magnitude(), 0.4f);
}

TEST(QuaternionfTest, given_quaternion_when_epsilonEqualsWithoutTolerance_then_bothPartsCount) {
    // 1. Arrange
    const Quaternionf original(Vector3Df(1.0f, 2.0f, 3.0f), 4.0f);

    // Action
    const BOOLEAN matchesItself = original.epsilonEquals(Quaternionf::copyOf(original));

    // Assert
    EXPECT_TRUE(matchesItself);
    EXPECT_FALSE(original.epsilonEquals(original.withMagnitude(4.1f)));
    EXPECT_FALSE(original.epsilonEquals(original.withDirection(Vector3Df(1.0f, 2.0f, 3.1f))));
}

TEST(QuaternionfTest, given_quaternion_when_written_then_bothPartsAreShown) {
    // 1. Arrange
    const Quaternionf q(Vector3Df(1.0f, 2.5f, -3.0f), 4.0f);

    // Action
    /// OWN: deleted in this function.
    String* text = q.toString();

    // Assert
    EXPECT_STREQ("<1.00, 2.50, -3.00> / 4.00", text->c_str());
    delete text;
}

TEST(QuaternionfTest, given_axisOfAnyLength_when_rotatingAroundIt_then_itTurnsAsTheMatrix) {
    // 1. Arrange
    const Vector3Df vector(0.3f, -2.0f, 1.5f);
    const Vector3Df axes[] = {Vector3Df(0.0f, 0.0f, 1.0f), Vector3Df(1.0f, -2.0f, 0.5f), Vector3Df(0.01f, 0.02f, 0.0f)};
    const float angles[] = {0.0f, 0.7f, -2.5f, 6.0f};
    int i;
    int j;

    for ( i = 0; i < 3; i++ ) {
        for ( j = 0; j < 4; j++ ) {
            // Action
            const Quaternionf turn = Quaternionf::axisRotation(angles[j], axes[i]);

            // Assert
            const Vector3Df expected = Matrix4x4f().axisRotation(angles[j], axes[i]).multiply(vector);
            EXPECT_NEAR(turn.length(), 1.0f, 1.0e-5f);
            EXPECT_TRUE(turn.rotate(vector).epsilonEquals(expected, 1.0e-5f));
        }
    }
}

TEST(QuaternionfTest, given_axisWithoutLength_when_rotatingAroundIt_then_nothingTurns) {
    // Action
    const Quaternionf turn = Quaternionf::axisRotation(0.7f, Vector3Df(0.0f, 0.0f, 0.0f));

    // Assert
    EXPECT_TRUE(turn.direction() == Vector3Df(0.0f, 0.0f, 0.0f));
    EXPECT_EQ(turn.magnitude(), 1.0f);
}

TEST(QuaternionfTest, given_eulerAngles_when_rotating_then_itTurnsAsTheMatrix) {
    // 1. Arrange
    const float angles[] = {-3.0f, -1.2f, 0.0f, 0.4f, 2.0f};
    const Vector3Df vector(0.3f, -2.0f, 1.5f);
    int i;
    int j;
    int k;

    for ( i = 0; i < 5; i++ ) {
        for ( j = 0; j < 5; j++ ) {
            for ( k = 0; k < 5; k++ ) {
                // Action
                const Quaternionf turn = Quaternionf::eulerAnglesRotation(angles[i], angles[j], angles[k]);

                // Assert
                const Vector3Df expected =
                    Matrix4x4f().eulerAnglesRotation(angles[i], angles[j], angles[k]).multiply(vector);
                EXPECT_NEAR(turn.length(), 1.0f, 1.0e-5f);
                EXPECT_TRUE(turn.rotate(vector).epsilonEquals(expected, 1.0e-5f));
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
    const Quaternionf identity(Vector3Df(0.0f, 0.0f, 0.0f), 1.0f);
    const Vector3Df vector(0.3f, -2.0f, 1.5f);

    // Action
    const Vector3Df turned = second.multiply(first).rotate(vector);

    // Assert
    EXPECT_TRUE(turned.epsilonEquals(second.rotate(first.rotate(vector)), 1.0e-5f));
    EXPECT_FALSE(turned.epsilonEquals(first.multiply(second).rotate(vector), 0.1f));
    EXPECT_TRUE(first.multiply(first.conjugated()).epsilonEquals(identity, 1.0e-5f));
}

VITRAL_TEST_MAIN()
