#include <memory>
#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

TEST(QuaterniondTest, RotationAndConjugate) {
    // 1. Arrange
    double half90 = M_PI / 4.0;
    Quaterniond q(Vector3Dd(0.0, 0.0, std::sin(half90)), std::cos(half90));

    // Action
    const Vector3Dd rotate = q.rotate(Vector3Dd(1,0,0));
    const Vector3Dd direction = q.conjugated().direction();
    const Vector3Dd product = q.direction().multiply(-1.0);

    // Assert
    EXPECT_TRUE(rotate.epsilonEquals(Vector3Dd(0,1,0), 1e-8));
    EXPECT_TRUE(direction.epsilonEquals(product, 1e-9));
}

const double EPS = 1.0e-9;

TEST(QuaterniondTest, given_copyFactory_when_copyingQuaternion_then_itKeepsValues) {
    // 1. Arrange
    Quaterniond source = Quaterniond(Vector3Dd(1.0, 2.0, 3.0), 4.0);

    // Action
    Quaterniond copy = Quaterniond::copyOf(source);
    Vector3Dd copyDirection = copy.direction();
    Vector3Dd sourceDirection = source.direction();
    double copyMagnitude = copy.magnitude();
    double sourceMagnitude = source.magnitude();

    // Assert

    EXPECT_TRUE(copyDirection.epsilonEquals(sourceDirection, EPS));
    EXPECT_EQ(copyMagnitude, sourceMagnitude);
}

TEST(QuaterniondTest, given_unitQuaternions_when_rotatingVector_then_matchesExpected) {
    double half90 = M_PI / 4.0;
    Quaterniond rotZ90 = Quaterniond(Vector3Dd(0.0, 0.0, std::sin(half90)), std::cos(half90));
    Quaterniond identity = Quaterniond(Vector3Dd(0.0, 0.0, 0.0), 1.0);
    struct Case {
        Quaterniond q;
        Vector3Dd input;
        Vector3Dd expected;
    };
    const Case cases[] = {
        {rotZ90, Vector3Dd(1.0, 0.0, 0.0), Vector3Dd(0.0, 1.0, 0.0)},
        {identity, Vector3Dd(2.0, -1.0, 0.5), Vector3Dd(2.0, -1.0, 0.5)}};
    for ( const Case &testCase : cases ) {
        const Quaterniond q = testCase.q;
        const Vector3Dd input = testCase.input;
        const Vector3Dd expected = testCase.expected;
        // Action
        Vector3Dd rotated = q.rotate(input);

        // Assert
        EXPECT_TRUE(rotated.epsilonEquals(expected, 1.0e-8));
    }
}

TEST(QuaterniondTest, given_nonZeroQuaternion_when_normalizingAndConjugating_then_normAndSignAreConsistent) {
    // 1. Arrange
    Quaterniond q = Quaterniond(Vector3Dd(0.0, 3.0, 4.0), 12.0);

    // Action
    Quaterniond normalized = q.normalized();
    Quaterniond conjugated = q.conjugated();
    Vector3Dd conjugatedDirection = conjugated.direction();
    Vector3Dd qDirection = q.direction();
    double conjugatedMagnitude = conjugated.magnitude();
    double qMagnitude = q.magnitude();

    // Assert
    EXPECT_NEAR(normalized.length(), 1.0, EPS);
    EXPECT_TRUE(conjugatedDirection.epsilonEquals(qDirection.multiply(-1.0), EPS));
    EXPECT_EQ(conjugatedMagnitude, qMagnitude);
}

TEST(QuaterniondTest, given_zeroQuaternion_when_normalized_then_itReturnsSameInstanceState) {
    // 1. Arrange
    Quaterniond q = Quaterniond(Vector3Dd(0.0, 0.0, 0.0), 0.0);

    // Action
    Quaterniond normalized = q.normalized();

    // Assert
    EXPECT_TRUE(normalized.epsilonEquals(q, 0.0));
}

TEST(QuaterniondTest, given_closeQuaternions_when_epsilonEquals_then_itDependsOnTolerance) {
    // 1. Arrange
    Quaterniond a = Quaterniond(Vector3Dd(0.0, 0.5, 0.0), 0.86602540378);
    Quaterniond b = Quaterniond(Vector3Dd(0.0, 0.5000001, 0.0), 0.86602540378);

    // Action
    bool isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-6);
    bool isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-9);

    // Assert
    EXPECT_TRUE(isFirstWithinTolerance);
    EXPECT_FALSE(isSecondWithinTolerance);

    // Action / Assert
    EXPECT_THROW(a.epsilonEquals(b, -1.0), java::IllegalArgumentException);
}

TEST(QuaterniondTest, given_quaternion_when_partsAreReplaced_then_theOriginalIsKept) {
    // 1. Arrange
    const Quaterniond zero = Quaterniond();

    // Action
    const Quaterniond identity = zero.withMagnitude(1.0);
    const Quaterniond pure = zero.withDirection(Vector3Dd(1.0, 2.0, 3.0));

    // Assert
    EXPECT_EQ(zero.length(), 0.0);
    EXPECT_EQ(identity.rotate(Vector3Dd(4.0, 5.0, 6.0)), Vector3Dd(4.0, 5.0, 6.0));
    EXPECT_EQ(pure.direction(), Vector3Dd(1.0, 2.0, 3.0));
    EXPECT_EQ(pure.magnitude(), 0.0);
}

TEST(QuaterniondTest, given_quaternion_when_epsilonEqualsWithoutTolerance_then_bothPartsCount) {
    // 1. Arrange
    const Quaterniond original = Quaterniond(Vector3Dd(1.0, 2.0, 3.0), 4.0);

    // Action
    const bool matchesItself = original.epsilonEquals(Quaterniond(original));

    // Assert
    EXPECT_TRUE(matchesItself);
    EXPECT_FALSE(original.epsilonEquals(original.withMagnitude(4.1)));
    EXPECT_FALSE(original.epsilonEquals(original.withDirection(Vector3Dd(1.0, 2.0, 3.1))));
}

TEST(QuaterniondTest, given_axisOfAnyLength_when_rotatingAroundIt_then_itTurnsAsTheMatrix) {
    // 1. Arrange
    const Vector3Dd vector(0.3, -2.0, 1.5);
    const Vector3Dd axes[] = {Vector3Dd(0.0, 0.0, 1.0), Vector3Dd(1.0, -2.0, 0.5), Vector3Dd(0.01, 0.02, 0.0)};
    const double angles[] = {0.0, 0.7, -2.5, 6.0};
    for ( const Vector3Dd& axis : axes ) {
        for ( const double angle : angles ) {
            // Action
            const Quaterniond turn = Quaterniond::axisRotation(angle, axis);

            // Assert
            EXPECT_NEAR(turn.length(), 1.0, 1.0e-14);
            EXPECT_TRUE(turn.rotate(vector).epsilonEquals(Matrix4x4d().axisRotation(angle, axis).multiply(vector), 1.0e-14));
        }
    }
}

TEST(QuaterniondTest, given_axisWithoutLength_when_rotatingAroundIt_then_nothingTurns) {
    // Action
    const Quaterniond turn = Quaterniond::axisRotation(0.7, Vector3Dd());

    // Assert
    EXPECT_EQ(turn.direction(), Vector3Dd());
    EXPECT_EQ(turn.magnitude(), 1.0);
}

TEST(QuaterniondTest, given_eulerAngles_when_rotating_then_itTurnsAsTheMatrix) {
    // 1. Arrange
    const double angles[] = {-3.0, -1.2, 0.0, 0.4, 2.0};
    const Vector3Dd vector(0.3, -2.0, 1.5);
    for ( const double yaw : angles ) {
        for ( const double pitch : angles ) {
            for ( const double roll : angles ) {
                // Action
                const Quaterniond turn = Quaterniond::eulerAnglesRotation(yaw, pitch, roll);

                // Assert
                EXPECT_NEAR(turn.length(), 1.0, 1.0e-14);
                EXPECT_TRUE(turn.rotate(vector).epsilonEquals(
                    Matrix4x4d().eulerAnglesRotation(yaw, pitch, roll).multiply(vector), 1.0e-14));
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
    const Vector3Dd vector(0.3, -2.0, 1.5);

    // Action
    const Vector3Dd turned = second.multiply(first).rotate(vector);

    // Assert
    EXPECT_TRUE(turned.epsilonEquals(second.rotate(first.rotate(vector)), 1.0e-14));
    EXPECT_FALSE(turned.epsilonEquals(first.multiply(second).rotate(vector), 0.1));
    EXPECT_TRUE(first.multiply(first.conjugated()).epsilonEquals(Quaterniond(Vector3Dd(), 1.0), 1.0e-14));
}

TEST(QuaterniondTest, given_quaternion_when_written_then_bothPartsAreShown) {
    // Action
    const std::unique_ptr<java::String> text(Quaterniond(Vector3Dd(1.0, 2.5, -3.0), 4.0).toString());

    // Assert
    EXPECT_STREQ("<1.00, 2.50, -3.00> / 4.00", text->c_str());
}
