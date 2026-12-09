#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/String.h"
#include <math.h>
#include "vsdk/toolkit/io/geometry/vrml/WrlTransformDecomposition.h"

const double TOLERANCE = 1e-12;

static void
expectMatrixNear(const Matrix4x4d &a, const Matrix4x4d &b, double tolerance = TOLERANCE)
{
    for ( int row = 0; row < 4; row++ ) {
        for ( int column = 0; column < 4; column++ ) {
            EXPECT_NEAR(a.get(row, column), b.get(row, column), tolerance);
        }
    }
}

/// T x R x SR x S x -SR, as a Transform with its center at the origin
static Matrix4x4d
transformOf(const Vector3Dd &translation, double angle, const Vector3Dd &axis, const Vector3Dd &scale,
    double scaleAngle, const Vector3Dd &scaleAxis)
{
    Matrix4x4d sr = Matrix4x4d().axisRotation(scaleAngle, scaleAxis.normalized());
    return Matrix4x4d().translation(translation)
        .multiply(Matrix4x4d().axisRotation(angle, axis.normalized()))
        .multiply(sr)
        .multiply(Matrix4x4d().scale(scale))
        .multiply(sr.transpose());
}


TEST(WrlTransformDecompositionTest, IdentityGivesTheDefaultFields)
{
    Matrix4x4d identity;
    WrlTransformDecomposition decomposition(identity);
    EXPECT_TRUE(decomposition.isWritable());
    EXPECT_EQ(decomposition.getRotationAngle(), 0.0);
    EXPECT_EQ(decomposition.getScaleOrientationAngle(), 0.0);
    EXPECT_EQ(decomposition.getScale().x(), 1.0);
    EXPECT_EQ(decomposition.getScale().y(), 1.0);
    EXPECT_EQ(decomposition.getScale().z(), 1.0);
    EXPECT_EQ(decomposition.getTranslation().length(), 0.0);
}

TEST(WrlTransformDecompositionTest, RotationAndTranslationKeepAUnitScale)
{
    Matrix4x4d map = transformOf(Vector3Dd(1, -2, 3), 2.0, Vector3Dd(1, 2, 3), Vector3Dd(1, 1, 1), 0, Vector3Dd(0, 0, 1));
    WrlTransformDecomposition decomposition(map);
    ASSERT_TRUE(decomposition.isWritable());
    EXPECT_NEAR(decomposition.getScale().x(), 1.0, TOLERANCE);
    EXPECT_NEAR(decomposition.getScale().y(), 1.0, TOLERANCE);
    EXPECT_NEAR(decomposition.getScale().z(), 1.0, TOLERANCE);
    EXPECT_EQ(decomposition.getScaleOrientationAngle(), 0.0);
    EXPECT_NEAR(decomposition.getRotationAngle(), 2.0, TOLERANCE);
    Vector3Dd axis = Vector3Dd(1, 2, 3).normalized();
    EXPECT_NEAR(decomposition.getRotationAxis().dotProduct(axis), 1.0, TOLERANCE);
    expectMatrixNear(decomposition.compose(), map);
}

TEST(WrlTransformDecompositionTest, UniformScaleNeedsNoScaleOrientation)
{
    Matrix4x4d map = transformOf(Vector3Dd(0, 0, 0), 0.7, Vector3Dd(0, 1, 0), Vector3Dd(2.5, 2.5, 2.5), 0,
        Vector3Dd(0, 0, 1));
    WrlTransformDecomposition decomposition(map);
    ASSERT_TRUE(decomposition.isWritable());
    EXPECT_EQ(decomposition.getScaleOrientationAngle(), 0.0);
    EXPECT_NEAR(decomposition.getScale().x(), 2.5, TOLERANCE);
    expectMatrixNear(decomposition.compose(), map);
}

/// Sorts the three values in increasing order
static void
sortThree(double values[3])
{
    int i;
    for ( i = 1; i < 3; i++ ) {
        double value = values[i];
        int j = i - 1;
        while ( j >= 0 && values[j] > value ) {
            values[j + 1] = values[j];
            j--;
        }
        values[j + 1] = value;
    }
}

TEST(WrlTransformDecompositionTest, NonUniformScaleAlongRotatedAxes)
{
    Matrix4x4d map = transformOf(Vector3Dd(4, 5, -6), 1.1, Vector3Dd(-1, 0.5, 2), Vector3Dd(0.5, 3, 7), 0.6,
        Vector3Dd(2, -1, 1));
    WrlTransformDecomposition decomposition(map);
    ASSERT_TRUE(decomposition.isWritable());
    double scales[3] = { decomposition.getScale().x(), decomposition.getScale().y(), decomposition.getScale().z() };
    sortThree(scales);
    EXPECT_NEAR(scales[0], 0.5, TOLERANCE);
    EXPECT_NEAR(scales[1], 3.0, TOLERANCE);
    EXPECT_NEAR(scales[2], 7.0, TOLERANCE);
    expectMatrixNear(decomposition.compose(), map);
}

TEST(WrlTransformDecompositionTest, AnyShearWithPositiveDeterminantIsWritable)
{
    double values[4][4] = {
        { 1.0, 0.8, -0.3, 2 },
        { 0.1, 2.0, 0.5, 3 },
        { -0.4, 0.2, 0.7, 4 },
        { 0, 0, 0, 1 }
    };
    Matrix4x4d map(values);
    ASSERT_GT(map.determinant(), 0.0);
    WrlTransformDecomposition decomposition(map);
    ASSERT_TRUE(decomposition.isWritable());
    expectMatrixNear(decomposition.compose(), map);
}

TEST(WrlTransformDecompositionTest, ReflectionsAndSingularMapsAreNotWritable)
{
    EXPECT_FALSE(WrlTransformDecomposition(Matrix4x4d().scale(1, -1, 1)).isWritable());
    EXPECT_FALSE(WrlTransformDecomposition(Matrix4x4d().scale(1, 0, 1)).isWritable());
}

TEST(WrlTransformDecompositionTest, AxisAndAngleOfRotationsNearAHalfTurn)
{
    const double angles[] = { 0.0, 1e-9, 0.5, M_PI / 2.0, 3.0, M_PI - 1e-9, M_PI };
    const Vector3Dd axes[] = { Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1), Vector3Dd(1, -2, 2) };
    int i;
    int j;
    for ( i = 0; i < 7; i++ ) {
        double angle = angles[i];
        for ( j = 0; j < 4; j++ ) {
            const Vector3Dd &direction = axes[j];
            Matrix4x4d rotation = Matrix4x4d().axisRotation(angle, direction.normalized());
            Vector3Dd axis;
            double recovered;
            WrlTransformDecomposition::axisAngleOf(rotation, &axis, &recovered);
            EXPECT_GE(recovered, 0.0);
            EXPECT_LE(recovered, M_PI);
            expectMatrixNear(Matrix4x4d().axisRotation(recovered, axis), rotation, 1e-9);
        }
    }
}

VITRAL_TEST_MAIN()
