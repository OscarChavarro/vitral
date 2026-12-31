#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

static const double EPS = 1.0e-9;

TEST(QuaterniondTest, RotationAndConjugate) {
    // 1. Arrange
    const double half90 = M_PI / 4.0;
    const Quaterniond q(Vector3Dd(0.0, 0.0, sin(half90)), cos(half90));

    // Action
    const Vector3Dd rotate = q.rotate(Vector3Dd(1.0, 0.0, 0.0));
    const Vector3Dd direction = q.conjugated().direction();
    const Vector3Dd product = q.direction().multiply(-1.0);

    // Assert
    EXPECT_TRUE(rotate.epsilonEquals(Vector3Dd(0.0, 1.0, 0.0), 1.0e-8));
    EXPECT_TRUE(direction.epsilonEquals(product, 1.0e-9));
}

TEST(QuaterniondTest, given_copyFactory_when_copyingQuaternion_then_itKeepsValues) {
    // 1. Arrange
    const Quaterniond source(Vector3Dd(1.0, 2.0, 3.0), 4.0);

    // Action
    const Quaterniond copy = Quaterniond::copyOf(source);

    // Assert
    EXPECT_TRUE(copy.direction().epsilonEquals(source.direction(), EPS));
    EXPECT_EQ(copy.magnitude(), source.magnitude());
}

TEST(QuaterniondTest, given_unitQuaternions_when_rotatingVector_then_matchesExpected) {
    // 1. Arrange
    const double half90 = M_PI / 4.0;
    const Quaterniond rotations[] = {
        Quaterniond(Vector3Dd(0.0, 0.0, sin(half90)), cos(half90)),
        Quaterniond(Vector3Dd(0.0, 0.0, 0.0), 1.0)
    };
    const Vector3Dd inputs[] = {Vector3Dd(1.0, 0.0, 0.0), Vector3Dd(2.0, -1.0, 0.5)};
    const Vector3Dd expected[] = {Vector3Dd(0.0, 1.0, 0.0), Vector3Dd(2.0, -1.0, 0.5)};
    int i;

    for ( i = 0; i < 2; i++ ) {
        // Action
        const Vector3Dd rotated = rotations[i].rotate(inputs[i]);

        // Assert
        EXPECT_TRUE(rotated.epsilonEquals(expected[i], 1.0e-8));
    }
}

TEST(QuaterniondTest, given_nonZeroQuaternion_when_normalizingAndConjugating_then_normAndSignAreConsistent) {
    // 1. Arrange
    const Quaterniond q(Vector3Dd(0.0, 3.0, 4.0), 12.0);

    // Action
    const Quaterniond normalized = q.normalized();
    const Quaterniond conjugated = q.conjugated();

    // Assert
    EXPECT_NEAR(normalized.length(), 1.0, EPS);
    EXPECT_TRUE(conjugated.direction().epsilonEquals(q.direction().multiply(-1.0), EPS));
    EXPECT_EQ(conjugated.magnitude(), q.magnitude());
}

TEST(QuaterniondTest, given_zeroQuaternion_when_normalized_then_itReturnsSameInstanceState) {
    // 1. Arrange
    const Quaterniond q(Vector3Dd(0.0, 0.0, 0.0), 0.0);

    // Action
    const Quaterniond normalized = q.normalized();

    // Assert
    EXPECT_TRUE(normalized.epsilonEquals(q, 0.0));
}

TEST(QuaterniondTest, given_closeQuaternions_when_epsilonEquals_then_itDependsOnTolerance) {
    // 1. Arrange
    const Quaterniond a(Vector3Dd(0.0, 0.5, 0.0), 0.86602540378);
    const Quaterniond b(Vector3Dd(0.0, 0.5000001, 0.0), 0.86602540378);

    // Action
    const BOOLEAN isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-6);
    const BOOLEAN isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-9);

    // Assert
    EXPECT_TRUE(isFirstWithinTolerance);
    EXPECT_FALSE(isSecondWithinTolerance);

    // Action / Assert
    EXPECT_THROW(a.epsilonEquals(b, -1.0), IllegalArgumentException);
}

TEST(QuaterniondTest, given_quaternion_when_partsAreReplaced_then_theOriginalIsKept) {
    // 1. Arrange
    const Quaterniond zero;

    // Action
    const Quaterniond identity = zero.withMagnitude(1.0);
    const Quaterniond pure = zero.withDirection(Vector3Dd(1.0, 2.0, 3.0));

    // Assert
    EXPECT_EQ(zero.length(), 0.0);
    EXPECT_TRUE(identity.rotate(Vector3Dd(4.0, 5.0, 6.0)) == Vector3Dd(4.0, 5.0, 6.0));
    EXPECT_TRUE(pure.direction() == Vector3Dd(1.0, 2.0, 3.0));
    EXPECT_EQ(pure.magnitude(), 0.0);
}

TEST(QuaterniondTest, given_quaternion_when_epsilonEqualsWithoutTolerance_then_bothPartsCount) {
    // 1. Arrange
    const Quaterniond original(Vector3Dd(1.0, 2.0, 3.0), 4.0);

    // Action
    const BOOLEAN matchesItself = original.epsilonEquals(Quaterniond::copyOf(original));

    // Assert
    EXPECT_TRUE(matchesItself);
    EXPECT_FALSE(original.epsilonEquals(original.withMagnitude(4.1)));
    EXPECT_FALSE(original.epsilonEquals(original.withDirection(Vector3Dd(1.0, 2.0, 3.1))));
}

TEST(QuaterniondTest, given_quaternion_when_written_then_bothPartsAreShown) {
    // 1. Arrange
    const Quaterniond q(Vector3Dd(1.0, 2.5, -3.0), 4.0);

    // Action
    /// OWN: deleted in this function.
    String* text = q.toString();

    // Assert
    EXPECT_STREQ("<1.00, 2.50, -3.00> / 4.00", text->c_str());
    delete text;
}

TEST(QuaterniondTest, given_axisOfAnyLength_when_rotatingAroundIt_then_itTurnsAsTheMatrix) {
    // 1. Arrange
    const Vector3Dd vector(0.3, -2.0, 1.5);
    const Vector3Dd axes[] = {Vector3Dd(0.0, 0.0, 1.0), Vector3Dd(1.0, -2.0, 0.5), Vector3Dd(0.01, 0.02, 0.0)};
    const double angles[] = {0.0, 0.7, -2.5, 6.0};
    int i;
    int j;

    for ( i = 0; i < 3; i++ ) {
        for ( j = 0; j < 4; j++ ) {
            // Action
            const Quaterniond turn = Quaterniond::axisRotation(angles[j], axes[i]);

            // Assert
            const Vector3Dd expected = Matrix4x4d().axisRotation(angles[j], axes[i]).multiply(vector);
            EXPECT_NEAR(turn.length(), 1.0, 1.0e-14);
            EXPECT_TRUE(turn.rotate(vector).epsilonEquals(expected, 1.0e-14));
        }
    }
}

TEST(QuaterniondTest, given_axisWithoutLength_when_rotatingAroundIt_then_nothingTurns) {
    // Action
    const Quaterniond turn = Quaterniond::axisRotation(0.7, Vector3Dd(0.0, 0.0, 0.0));

    // Assert
    EXPECT_TRUE(turn.direction() == Vector3Dd(0.0, 0.0, 0.0));
    EXPECT_EQ(turn.magnitude(), 1.0);
}

TEST(QuaterniondTest, given_eulerAngles_when_rotating_then_itTurnsAsTheMatrix) {
    // 1. Arrange
    const double angles[] = {-3.0, -1.2, 0.0, 0.4, 2.0};
    const Vector3Dd vector(0.3, -2.0, 1.5);
    int i;
    int j;
    int k;

    for ( i = 0; i < 5; i++ ) {
        for ( j = 0; j < 5; j++ ) {
            for ( k = 0; k < 5; k++ ) {
                // Action
                const Quaterniond turn = Quaterniond::eulerAnglesRotation(angles[i], angles[j], angles[k]);

                // Assert
                const Vector3Dd expected =
                    Matrix4x4d().eulerAnglesRotation(angles[i], angles[j], angles[k]).multiply(vector);
                EXPECT_NEAR(turn.length(), 1.0, 1.0e-14);
                EXPECT_TRUE(turn.rotate(vector).epsilonEquals(expected, 1.0e-14));
            }
        }
    }
}

TEST(QuaterniondTest, given_turnsAroundTheAxes_when_multiplied_then_theyAreTheEulerAngles) {
    // 1. Arrange
    const Quaterniond yaw = Quaterniond::axisRotation(0.4, Vector3Dd(0.0, 0.0, 1.0));
    const Quaterniond pitch = Quaterniond::axisRotation(-1.2, Vector3Dd(0.0, -1.0, 0.0));
    const Quaterniond roll = Quaterniond::axisRotation(2.0, Vector3Dd(1.0, 0.0, 0.0));

    // Action
    const Quaterniond product = yaw.multiply(pitch.multiply(roll));

    // Assert
    EXPECT_TRUE(product.epsilonEquals(Quaterniond::eulerAnglesRotation(0.4, -1.2, 2.0), 1.0e-14));
}

TEST(QuaterniondTest, given_twoTurns_when_multiplied_then_theSecondOneIsDoneFirst) {
    // 1. Arrange
    const Quaterniond first = Quaterniond::axisRotation(0.7, Vector3Dd(1.0, 2.0, 3.0));
    const Quaterniond second = Quaterniond::axisRotation(-1.1, Vector3Dd(-2.0, 0.5, 1.0));
    const Quaterniond identity(Vector3Dd(0.0, 0.0, 0.0), 1.0);
    const Vector3Dd vector(0.3, -2.0, 1.5);

    // Action
    const Vector3Dd turned = second.multiply(first).rotate(vector);

    // Assert
    EXPECT_TRUE(turned.epsilonEquals(second.rotate(first.rotate(vector)), 1.0e-14));
    EXPECT_FALSE(turned.epsilonEquals(first.multiply(second).rotate(vector), 0.1));
    EXPECT_TRUE(first.multiply(first.conjugated()).epsilonEquals(identity, 1.0e-14));
}

VITRAL_TEST_MAIN()
