#include <memory>
#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"

TEST(Matrix4x4dTest, TranslationRotationInverse) {
    // 1. Arrange
    Matrix4x4d t = Matrix4x4d().translation(5, -2, 1.5);
    Matrix4x4d r = Matrix4x4d().axisRotation(M_PI/2.0, 0,0,1);
    Matrix4x4d m = Matrix4x4d().scale(2,3,4).multiply(Matrix4x4d().translation(5,-1,2));

    // Action
    const Vector3Dd product1 = t.multiply(Vector3Dd(1,2,3));
    const Vector3Dd product2 = r.multiply(Vector3Dd(1,0,0));
    const Matrix4x4d product3 = m.multiply(m.invert());

    // Assert
    EXPECT_TRUE(product1.epsilonEquals(Vector3Dd(6,0,4.5), 1e-9));
    EXPECT_TRUE(product2.epsilonEquals(Vector3Dd(0,1,0), 1e-8));
    EXPECT_TRUE(product3.epsilonEquals(Matrix4x4d(), 1e-6));
}

TEST(Matrix4x4dTest, ScaleOfAnySizeIsInvertible) {
    // 1. Arrange
    const double factors[] = {0.005, 0.001, 10000.0};
    int k;
    int i;

    for ( k = 0; k < 3; k++ ) {
        // Action
        const Matrix4x4d inverse =
            Matrix4x4d().scale(factors[k], factors[k], factors[k]).invert();

        // Assert
        for ( i = 0; i < 3; i++ ) {
            EXPECT_NEAR(inverse.get(i, i) * factors[k], 1.0, 1.0e-9);
        }
        EXPECT_NEAR(inverse.get(3, 3), 1.0, 1.0e-9);
    }
}

TEST(Matrix4x4dTest, SingularMatrixIsNotInvertible) {
    // 1. Arrange
    const Matrix4x4d flat = Matrix4x4d().scale(1.0, 1.0, 0.0);

    // Action / Assert
    EXPECT_THROW(flat.invert(), VSDKFatalException);
}

const double EPS = 1.0e-9;

TEST(Matrix4x4dTest, given_translationMatrix_when_multiplyingPoint_then_coordinatesAreTranslated) {
    struct Case {
        Matrix4x4d translation;
        Vector3Dd point;
        Vector3Dd expected;
    };
    const Case cases[] = {
        {Matrix4x4d().translation(5.0, -2.0, 1.5), Vector3Dd(1.0, 2.0, 3.0), Vector3Dd(6.0, 0.0, 4.5)},
        {Matrix4x4d().translation(0.0, 0.0, 0.0), Vector3Dd(1.0e-12, -1.0e-12, 0.0), Vector3Dd(1.0e-12, -1.0e-12, 0.0)}};
    for ( const Case &testCase : cases ) {
        const Matrix4x4d translation = testCase.translation;
        const Vector3Dd point = testCase.point;
        const Vector3Dd expected = testCase.expected;
        // Action
        Vector3Dd moved = translation.multiply(point);

        // Assert
        EXPECT_TRUE(moved.epsilonEquals(expected, 1.0e-9));
    }
}

TEST(Matrix4x4dTest, given_axisRotation_when_axisIsDegenerateOrValid_then_itBehavesAsExpected) {
    struct Case {
        double angle;
        Vector3Dd axis;
        Vector3Dd input;
        Vector3Dd expected;
    };
    const Case cases[] = {
        {M_PI / 2.0, Vector3Dd(0.0, 0.0, 1.0), Vector3Dd(1.0, 0.0, 0.0), Vector3Dd(0.0, 1.0, 0.0)},
        {M_PI / 3.0, Vector3Dd(0.0, 0.0, 0.0), Vector3Dd(2.0, -1.0, 0.5), Vector3Dd(2.0, -1.0, 0.5)}};
    for ( const Case &testCase : cases ) {
        const double angle = testCase.angle;
        const Vector3Dd axis = testCase.axis;
        const Vector3Dd input = testCase.input;
        const Vector3Dd expected = testCase.expected;
        // Action
        Matrix4x4d rotation = Matrix4x4d().axisRotation(angle, axis);
        Vector3Dd result = rotation.multiply(input);

        // Assert
        EXPECT_TRUE(result.epsilonEquals(expected, 1.0e-8));
    }
}

TEST(Matrix4x4dTest, given_rotationMatrix_when_convertingToQuaternionAndBack_then_rotationStaysEquivalent) {
    // 1. Arrange
    Matrix4x4d rotation = Matrix4x4d().axisRotation(M_PI / 3.0, 0.0, 0.0, 1.0);

    Vector3Dd ref = Vector3Dd(1.0, 0.0, 0.0);

    // Action
    Quaterniond q = rotation.exportToQuaternion().normalized();
    Matrix4x4d rebuilt = Matrix4x4d().importFromQuaternion(q);
    Vector3Dd r1 = rotation.multiply(ref);
    Vector3Dd r2 = rebuilt.multiply(ref);

    // Assert
    EXPECT_TRUE(r2.epsilonEquals(r1, 1.0e-6));
}

TEST(Matrix4x4dTest, given_affineMatrix_when_inverting_then_productIsIdentity) {
    // 1. Arrange
    Matrix4x4d matrix = Matrix4x4d()
        .scale(2.0, 3.0, 4.0)
        .multiply(Matrix4x4d().translation(5.0, -1.0, 2.0));

    // Action
    Matrix4x4d inverse = matrix.invert();
    Matrix4x4d identity = matrix.multiply(inverse);

    // Assert
    EXPECT_TRUE(identity.epsilonEquals(Matrix4x4d(), 1.0e-6));
}

TEST(Matrix4x4dTest, given_matrix_when_withoutTranslation_then_translationIsRemovedOnly) {
    // 1. Arrange
    Matrix4x4d matrix = Matrix4x4d().translation(3.0, -2.0, 5.0)
        .multiply(Matrix4x4d().scale(2.0, 2.0, 2.0));

    // Action
    Matrix4x4d noTranslation = matrix.withoutTranslation();

    Vector3Dd translation = noTranslation.extractTranslation();

    // Assert
    EXPECT_TRUE(translation.epsilonEquals(Vector3Dd(0.0, 0.0, 0.0), EPS));
}

TEST(Matrix4x4dTest, given_closeMatrices_when_epsilonEquals_then_itDependsOnTolerance) {
    // 1. Arrange
    Matrix4x4d a = Matrix4x4d();
    Matrix4x4d b = a.withVal(0, 1, 1.0e-7);

    // Action
    bool isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-6);
    bool isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-9);

    // Assert
    EXPECT_TRUE(isFirstWithinTolerance);
    EXPECT_FALSE(isSecondWithinTolerance);

    // Action / Assert
    EXPECT_THROW(a.epsilonEquals(b, -1.0), java::IllegalArgumentException);
}

TEST(Matrix4x4dTest, given_identityMatrix_when_multiplied_then_itActsAsNeutralElement) {
    // 1. Arrange
    Matrix4x4d identity = Matrix4x4d::identityMatrix();
    Matrix4x4d matrix = Matrix4x4d().translation(2.0, -3.0, 1.0)
        .multiply(Matrix4x4d().scale(1.5, 2.0, 0.5));

    // Action
    Matrix4x4d identityProduct = identity.multiply(matrix);
    Matrix4x4d matrixProduct = matrix.multiply(identity);

    // Assert
    EXPECT_TRUE(identityProduct.epsilonEquals(matrix, EPS));
    EXPECT_TRUE(matrixProduct.epsilonEquals(matrix, EPS));
}

TEST(Matrix4x4dTest, given_identityAndScale_when_checkingDeterminant_then_valuesAreExpected) {
    // 1. Arrange
    Matrix4x4d identity = Matrix4x4d::identityMatrix();
    Matrix4x4d scale = Matrix4x4d().scale(2.0, 3.0, 4.0);

    // Action
    double identityDeterminant = identity.determinant();
    double scaleDeterminant = scale.determinant();

    // Assert
    EXPECT_NEAR(identityDeterminant, 1.0, EPS);
    EXPECT_NEAR(scaleDeterminant, 24.0, 1.0e-9);
}

TEST(Matrix4x4dTest, given_anyMatrix_when_transposedTwice_then_originalIsRecovered) {
    // 1. Arrange
    Matrix4x4d matrix = Matrix4x4d()
        .withVal(0, 1, 2.0)
        .withVal(1, 2, -3.0)
        .withVal(2, 3, 4.0)
        .withVal(3, 0, -1.0);

    // Action
    Matrix4x4d rebuilt = matrix.transpose().transpose();

    // Assert
    EXPECT_TRUE(rebuilt.epsilonEquals(matrix, EPS));
}

static Matrix4x4d sequentialMatrix()
{
    Matrix4x4d matrix = Matrix4x4d();
    for ( int row = 0; row < 4; row++ ) {
        for ( int column = 0; column < 4; column++ ) {
            matrix = matrix.withVal(row, column, 10 * row + column);
        }
    }
    return matrix;
}

TEST(Matrix4x4dTest, given_matrix_when_exportedToArrays_then_rowAndColumnOrdersAreRespected) {
    // 1. Arrange
    const Matrix4x4d matrix = sequentialMatrix();

    // Action
    const auto rowDoubles = matrix.exportToDoubleArrayRowOrder();
    const auto rowFloats = matrix.exportToFloatArrayRowOrder();
    const auto columnDoubles = matrix.exportToDoubleArrayColumnOrder();
    const auto columnFloats = matrix.exportToFloatArrayColumnOrder();

    // Assert
    expectElements({0, 1, 2, 3, 10, 11, 12, 13, 20, 21, 22, 23, 30, 31, 32, 33}, rowDoubles);
    expectElements({0, 1, 2, 3, 10, 11, 12, 13, 20, 21, 22, 23, 30, 31, 32, 33}, rowFloats);
    expectElements({0, 10, 20, 30, 1, 11, 21, 31, 2, 12, 22, 32, 3, 13, 23, 33}, columnDoubles);
    expectElements({0, 10, 20, 30, 1, 11, 21, 31, 2, 12, 22, 32, 3, 13, 23, 33}, columnFloats);
    delete[] rowDoubles;
    delete[] rowFloats;
    delete[] columnDoubles;
    delete[] columnFloats;
}

TEST(Matrix4x4dTest, given_matrix_when_copied_then_copiesAreEqualAndIndependentOfTheSourceArray) {
    // 1. Arrange
    const Matrix4x4d matrix = sequentialMatrix();
    double **copy = matrix.toArrayCopy();
    double values[4][4];
    for ( int row = 0; row < 4; row++ ) {
        for ( int column = 0; column < 4; column++ ) {
            values[row][column] = copy[row][column];
        }
        delete[] copy[row];
    }
    delete[] copy;

    // Action
    const Matrix4x4d fromArray = Matrix4x4d::copyOf(values);
    const Matrix4x4d fromMatrix = Matrix4x4d::copyOf(matrix);
    values[2][1] = -1;

    // Assert
    EXPECT_EQ(fromArray, matrix);
    EXPECT_EQ(fromMatrix, matrix);
    EXPECT_EQ(matrix.get(2, 1), 21);
    EXPECT_EQ(fromArray.get(2, 1), 21);
}

TEST(Matrix4x4dTest, given_matrices_when_comparedWithEquals_then_everyElementCounts) {
    // 1. Arrange
    const Matrix4x4d matrix = sequentialMatrix();

    for ( int row = 0; row < 4; row++ ) {
        for ( int column = 0; column < 4; column++ ) {
            // Action
            const Matrix4x4d changed = matrix.withVal(row, column, -7);

            // Assert
            EXPECT_FALSE(changed == matrix);
            EXPECT_FALSE(changed.epsilonEquals(matrix));
        }
    }
    EXPECT_EQ(matrix, matrix);
    EXPECT_TRUE(matrix.epsilonEquals(sequentialMatrix()));
}

/**
Rotations of half a turn or nearly so have negative or null trace, so each
axis exercises the branch of its largest diagonal element.
*/
TEST(Matrix4x4dTest, given_rotationOfAnyAngle_when_convertedToQuaternion_then_itIsTheHalfAngleQuaternion) {
    struct Case {
        double x;
        double y;
        double z;
        double degrees;
    };
    const Case cases[] = {
        {1, 0, 0, 180},
        {0, 1, 0, 180},
        {0, 0, 1, 180},
        {3, 1, -1, 170},
        {-1, 3, 1, 170},
        {1, -1, 3, 170},
        {1, 1, 1, 120},
        {1, 2, 3, 75}};
    for ( const Case &testCase : cases ) {
        const double x = testCase.x;
        const double y = testCase.y;
        const double z = testCase.z;
        const double degrees = testCase.degrees;
        // 1. Arrange
        const double angle = java::Math::toRadians(degrees);
        const Matrix4x4d rotation = Matrix4x4d().axisRotation(angle, x, y, z);
        const Vector3Dd axis = Vector3Dd(x, y, z).normalized();

        // Action
        const Quaterniond quaternion = rotation.exportToQuaternion();
        const Matrix4x4d rebuilt = Matrix4x4d().importFromQuaternion(quaternion);

        // Assert
        EXPECT_NEAR(quaternion.length(), 1.0, 1.0e-7);
        EXPECT_NEAR(std::abs(quaternion.magnitude()), std::cos(angle / 2.0), 1.0e-7);
        EXPECT_NEAR(std::abs(quaternion.direction().dotProduct(axis)), std::sin(angle / 2.0), 1.0e-7);
        EXPECT_TRUE(rebuilt.epsilonEquals(rotation, 1.0e-7));
    }
}

TEST(Matrix4x4dTest, given_eulerAngles_when_recoveredFromTheirRotation_then_theyAreTheSame) {
    struct Case {
        double yaw;
        double pitch;
        double roll;
    };
    const Case cases[] = {
        {0, 0, 0},
        {30, 20, 10},
        {30, 20, -10},
        {150, -60, 100},
        {-150, 60, -100},
        {-45, 0, 0},
        {0, -45, 0},
        {0, 0, 45}};
    for ( const Case &testCase : cases ) {
        const double yaw = testCase.yaw;
        const double pitch = testCase.pitch;
        const double roll = testCase.roll;
        // 1. Arrange
        const double tolerance = 1.0e-7;
        const Matrix4x4d rotation = Matrix4x4d().eulerAnglesRotation(
            java::Math::toRadians(yaw), java::Math::toRadians(pitch), java::Math::toRadians(roll));

        // Action
        const double recoveredYaw = rotation.obtainEulerYawAngle();
        const double recoveredPitch = rotation.obtainEulerPitchAngle();
        const double recoveredRoll = rotation.obtainEulerRollAngle();

        // Assert
        EXPECT_NEAR(recoveredYaw, java::Math::toRadians(yaw), tolerance);
        EXPECT_NEAR(recoveredPitch, java::Math::toRadians(pitch), tolerance);
        EXPECT_NEAR(recoveredRoll, java::Math::toRadians(roll), tolerance);
    }
}

/**
With the local x axis on the vertical, yaw and roll turn around the same
line: the angles are not unique but the rotation they build is.
*/
TEST(Matrix4x4dTest, given_verticalDirection_when_eulerAnglesAreRecovered_then_theyBuildTheSameRotation) {
    struct Case {
        double pitch;
        double yaw;
        double roll;
    };
    const Case cases[] = {
        {90, 40, 0},
        {90, -120, 0},
        {-90, 40, 0},
        {-90, -120, 0}};
    for ( const Case &testCase : cases ) {
        const double pitch = testCase.pitch;
        const double yaw = testCase.yaw;
        const double roll = testCase.roll;
        // 1. Arrange
        const Matrix4x4d rotation = Matrix4x4d().eulerAnglesRotation(
            java::Math::toRadians(yaw), java::Math::toRadians(pitch), java::Math::toRadians(roll));

        // Action
        const Matrix4x4d rebuilt = Matrix4x4d().eulerAnglesRotation(
            rotation.obtainEulerYawAngle(), rotation.obtainEulerPitchAngle(),
            rotation.obtainEulerRollAngle());

        // Assert
        EXPECT_TRUE(rebuilt.epsilonEquals(rotation, 1.0e-7));
    }
}

/**
The canonical perspective projects over the plane z = 0 from an eye at
distance 1: eye, point and image are on one line.
*/
TEST(Matrix4x4dTest, given_point_when_canonicalPerspectiveProjection_then_imageIsOnTheLineToTheEye) {
    // 1. Arrange
    const Matrix4x4d projection = Matrix4x4d().canonicalPerspectiveProjection();
    const Vector4Dd point = Vector4Dd(2, -3, -4, 1);

    // Action
    const Vector4Dd image = projection.multiply(point).dividedByW();

    // Assert
    // From (0, 0, 1), z = 0 is reached at 1 / 5 of the way to z = -4
    EXPECT_TRUE(image.epsilonEquals( Vector4Dd(0.4, -0.6, 0, 1), 1.0e-12));
}

/// The determinants are 1.25e-7, 1e-9 and 1e12
TEST(Matrix4x4dTest, given_scaleOfAnySize_when_inverted_then_itIsTheInverseScale) {
    for ( const double factor : {0.005, 0.001, 10000.0} ) {
        // 1. Arrange
        const Matrix4x4d scale = Matrix4x4d().scale(factor, factor, factor);

        // Action
        const Matrix4x4d inverse = scale.invert();

        // Assert
        for ( int i = 0; i < 3; i++ ) {
            EXPECT_NEAR(inverse.get(i, i) * factor, 1.0, 1.0e-9);
        }
        EXPECT_NEAR(inverse.get(3, 3), 1.0, 1.0e-9);
    }
}

TEST(Matrix4x4dTest, given_singularMatrix_when_inverted_then_exceptionIsThrown) {
    // 1. Arrange
    const Matrix4x4d flat = Matrix4x4d().scale(1.0, 1.0, 0.0);
    // The third row is the sum of the other ones
    const double dependentRows[4][4] = {
        {0.1, 0.2, 0.3, 0}, {0.4, 0.5, 0.7, 0}, {0.5, 0.7, 1.0, 0}, {0, 0, 0, 1}};
    const Matrix4x4d dependent(dependentRows);

    // Action / Assert
    EXPECT_THROW(flat.invert(), VSDKFatalException);
    // MESSAGE hasMessageContaining "determinant"
    EXPECT_THROW(dependent.invert(), VSDKFatalException);
}

TEST(Matrix4x4dTest, given_matrix_when_written_then_thereIsALinePerRow) {
    // 1. Arrange
    const Matrix4x4d matrix = Matrix4x4d().withVal(0, 1, 2.5).withVal(3, 2, -1.0);

    // Action
    const std::unique_ptr<java::String> text(matrix.toString());

    // Assert
    EXPECT_STREQ("\n------------------------------\n1.00 2.50 0.00 0.00 \n0.00 1.00 0.00 0.00 \n"
        "0.00 0.00 1.00 0.00 \n0.00 0.00 -1.00 1.00 \n------------------------------\n", text->c_str());
}

TEST(Matrix4x4dTest, given_equalMatrices_when_hashed_then_theyHaveTheSameCode) {
    // 1. Arrange
    const Matrix4x4d first = Matrix4x4d().withVal(0, 1, 2.5).withVal(3, 2, -1.0);
    const Matrix4x4d second = Matrix4x4d().withVal(0, 1, 2.5).withVal(3, 2, -1.0);

    // Action / Assert
    EXPECT_EQ(first.hashCode(), second.hashCode());
    EXPECT_NE(first.hashCode(), Matrix4x4d().hashCode());
    EXPECT_NE(first.hashCode(), second.withVal(3, 3, 7.0).hashCode());
}

/// A point moves with the translation of the last row; a direction does not
TEST(Matrix4x4dTest, given_rowVector_when_transformed_then_onlyPointsAreTranslated) {
    // 1. Arrange
    const Matrix4x4d matrix = Matrix4x4d().withVal(0, 1, 2.0).withVal(3, 0, 10.0).withVal(3, 1, 20.0)
        .withVal(3, 2, 30.0);
    const Vector3Dd v(1, 2, 3);

    // Action / Assert
    EXPECT_TRUE(matrix.transformPoint(v).equals(Vector3Dd(11, 24, 33)));
    EXPECT_TRUE(matrix.transformDirection(v).equals(Vector3Dd(1, 4, 3)));
}
