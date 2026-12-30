#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix3x3d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixExceptions.h"

static const Matrix3x3d A(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 10.0);
static const Vector3Dd V(1.0, -2.0, 3.0);

static void expectVector(const Vector3Dd& v, double x, double y, double z)
{
    EXPECT_EQ(v.x(), x);
    EXPECT_EQ(v.y(), y);
    EXPECT_EQ(v.z(), z);
}

TEST(Matrix3x3dTest, IdentityZeroAndDiagonal) {
    EXPECT_TRUE(Matrix3x3d() == Matrix3x3d(1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0));
    EXPECT_TRUE(Matrix3x3d::identityMatrix().equals(Matrix3x3d()));
    expectVector(Matrix3x3d::zeroMatrix().multiply(V), 0.0, 0.0, 0.0);
    expectVector(Matrix3x3d::diagonal(2.0, 3.0, 4.0).multiply(V), 2.0, -6.0, 12.0);
}

TEST(Matrix3x3dTest, RowsAndColumns) {
    EXPECT_EQ(A.get(1, 2), 6.0);
    EXPECT_EQ(A.get(2, 1), 8.0);
    expectVector(A.getRow(1), 4.0, 5.0, 6.0);
    expectVector(A.getColumn(1), 2.0, 5.0, 8.0);
    EXPECT_TRUE(Matrix3x3d::fromRows(A.getRow(0), A.getRow(1), A.getRow(2)) == A);
    EXPECT_TRUE(Matrix3x3d::fromColumns(A.getColumn(0), A.getColumn(1), A.getColumn(2)) == A);
}

TEST(Matrix3x3dTest, WithValKeepsTheOriginal) {
    const Matrix3x3d b = A.withVal(0, 2, -1.0);

    EXPECT_EQ(b.get(0, 2), -1.0);
    EXPECT_EQ(b.get(2, 0), 7.0);
    EXPECT_EQ(A.get(0, 2), 3.0);
}

TEST(Matrix3x3dTest, AddSubtractAndScale) {
    EXPECT_TRUE(A.add(A) == A.multiply(2.0));
    EXPECT_TRUE(A.subtract(A) == Matrix3x3d::zeroMatrix());
}

TEST(Matrix3x3dTest, MultiplyVectorAsColumn) {
    expectVector(A.multiply(V), 6.0, 12.0, 21.0);
}

TEST(Matrix3x3dTest, MultiplyComposes) {
    const Matrix3x3d b(0.0, 1.0, 0.0, 0.0, 0.0, 2.0, 1.0, 0.0, 0.0);
    const Vector3Dd stepwise = A.multiply(b.multiply(V));

    expectVector(A.multiply(b).multiply(V), stepwise.x(), stepwise.y(), stepwise.z());
    EXPECT_FALSE(A.multiply(b) == b.multiply(A));
    EXPECT_TRUE(A.multiply(Matrix3x3d()) == A);
}

TEST(Matrix3x3dTest, TransposeAndDeterminant) {
    EXPECT_TRUE(A.transpose() == Matrix3x3d(1.0, 4.0, 7.0, 2.0, 5.0, 8.0, 3.0, 6.0, 10.0));
    EXPECT_EQ(A.determinant(), -3.0);
}

TEST(Matrix3x3dTest, CrossAndOuterProduct) {
    const Vector3Dd w(4.0, 5.0, -6.0);
    const Vector3Dd cross = V.crossProduct(w);
    const Vector3Dd projected = V.multiply(V.dotProduct(w));

    expectVector(Matrix3x3d::crossProductMatrix(V).multiply(w), cross.x(), cross.y(), cross.z());
    expectVector(Matrix3x3d::outerProduct(V).multiply(w), projected.x(), projected.y(), projected.z());
}

TEST(Matrix3x3dTest, AxisRotationIsCounterclockwiseAndNormalizesTheAxis) {
    const Matrix3x3d r = Matrix3x3d::axisRotation(M_PI / 2.0, Vector3Dd(0.0, 0.0, 5.0));
    const Matrix3x3d g = Matrix3x3d::axisRotation(0.7, V);

    EXPECT_TRUE(r.epsilonEquals(Matrix3x3d(0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0), 1e-15));
    EXPECT_TRUE(g.multiply(g.transpose()).epsilonEquals(Matrix3x3d(), 1e-15));
    EXPECT_NEAR(g.determinant(), 1.0, 1e-15);
    EXPECT_LT(g.multiply(V).subtract(V).length(), 1e-15);
}

TEST(Matrix3x3dTest, Inverse) {
    EXPECT_TRUE(A.multiply(A.inverse()).epsilonEquals(Matrix3x3d(), 1e-14));
    EXPECT_TRUE(A.inverse().multiply(A).epsilonEquals(Matrix3x3d(), 1e-14));
}

TEST(Matrix3x3dTest, SingularityDoesNotDependOnTheScale) {
    const Matrix3x3d singular(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0);

    EXPECT_TRUE(A.multiply(1e-80).isInvertible());
    EXPECT_FALSE(singular.multiply(1e+80).isInvertible());
    EXPECT_FALSE(Matrix3x3d::zeroMatrix().isInvertible());
    EXPECT_THROW(singular.inverse(), MatrixSingularException);
}

TEST(Matrix3x3dTest, EpsilonEquals) {
    EXPECT_TRUE(A.epsilonEquals(A.withVal(1, 1, 5.001), 0.01));
    EXPECT_FALSE(A.epsilonEquals(A.withVal(1, 1, 5.1), 0.01));
}

VITRAL_TEST_MAIN()
