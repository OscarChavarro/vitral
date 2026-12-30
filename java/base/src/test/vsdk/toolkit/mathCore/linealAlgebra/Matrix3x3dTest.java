package vsdk.toolkit.mathCore.linealAlgebra;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.exceptions.MatrixSingularException;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectThrow;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Matrix3x3dTest.cpp`;
each test method has the name of its cpp test.
*/
class Matrix3x3dTest
{
    private static final Matrix3x3d A = new Matrix3x3d(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 10.0);
    private static final Vector3Dd V = new Vector3Dd(1.0, -2.0, 3.0);

    private static void expectVector(Vector3Dd v, double x, double y, double z)
    {
        expectEq(v.x(), x);
        expectEq(v.y(), y);
        expectEq(v.z(), z);
    }

    @Test
    void IdentityZeroAndDiagonal()
    {
        expectTrue(new Matrix3x3d().equals(new Matrix3x3d(1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0)));
        expectTrue(Matrix3x3d.identityMatrix().equals(new Matrix3x3d()));
        expectVector(Matrix3x3d.zeroMatrix().multiply(V), 0.0, 0.0, 0.0);
        expectVector(Matrix3x3d.diagonal(2.0, 3.0, 4.0).multiply(V), 2.0, -6.0, 12.0);
    }

    @Test
    void RowsAndColumns()
    {
        expectEq(A.get(1, 2), 6.0);
        expectEq(A.get(2, 1), 8.0);
        expectVector(A.getRow(1), 4.0, 5.0, 6.0);
        expectVector(A.getColumn(1), 2.0, 5.0, 8.0);
        expectTrue(Matrix3x3d.fromRows(A.getRow(0), A.getRow(1), A.getRow(2)).equals(A));
        expectTrue(Matrix3x3d.fromColumns(A.getColumn(0), A.getColumn(1), A.getColumn(2)).equals(A));
    }

    @Test
    void WithValKeepsTheOriginal()
    {
        final Matrix3x3d b = A.withVal(0, 2, -1.0);

        expectEq(b.get(0, 2), -1.0);
        expectEq(b.get(2, 0), 7.0);
        expectEq(A.get(0, 2), 3.0);
    }

    @Test
    void AddSubtractAndScale()
    {
        expectTrue(A.add(A).equals(A.multiply(2.0)));
        expectTrue(A.subtract(A).equals(Matrix3x3d.zeroMatrix()));
    }

    @Test
    void MultiplyVectorAsColumn()
    {
        expectVector(A.multiply(V), 6.0, 12.0, 21.0);
    }

    @Test
    void MultiplyComposes()
    {
        final Matrix3x3d b = new Matrix3x3d(0.0, 1.0, 0.0, 0.0, 0.0, 2.0, 1.0, 0.0, 0.0);
        final Vector3Dd stepwise = A.multiply(b.multiply(V));

        expectVector(A.multiply(b).multiply(V), stepwise.x(), stepwise.y(), stepwise.z());
        expectFalse(A.multiply(b).equals(b.multiply(A)));
        expectTrue(A.multiply(new Matrix3x3d()).equals(A));
    }

    @Test
    void TransposeAndDeterminant()
    {
        expectTrue(A.transpose().equals(new Matrix3x3d(1.0, 4.0, 7.0, 2.0, 5.0, 8.0, 3.0, 6.0, 10.0)));
        expectEq(A.determinant(), -3.0);
    }

    @Test
    void CrossAndOuterProduct()
    {
        final Vector3Dd w = new Vector3Dd(4.0, 5.0, -6.0);
        final Vector3Dd cross = V.crossProduct(w);
        final Vector3Dd projected = V.multiply(V.dotProduct(w));

        expectVector(Matrix3x3d.crossProductMatrix(V).multiply(w), cross.x(), cross.y(), cross.z());
        expectVector(Matrix3x3d.outerProduct(V).multiply(w), projected.x(), projected.y(), projected.z());
    }

    @Test
    void AxisRotationIsCounterclockwiseAndNormalizesTheAxis()
    {
        final Matrix3x3d r = Matrix3x3d.axisRotation(Math.PI / 2.0, new Vector3Dd(0.0, 0.0, 5.0));
        final Matrix3x3d g = Matrix3x3d.axisRotation(0.7, V);

        expectTrue(r.epsilonEquals(new Matrix3x3d(0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0), 1e-15));
        expectTrue(g.multiply(g.transpose()).epsilonEquals(new Matrix3x3d(), 1e-15));
        expectNear(g.determinant(), 1.0, 1e-15);
        expectLt(g.multiply(V).subtract(V).length(), 1e-15);
    }

    @Test
    void Inverse()
    {
        expectTrue(A.multiply(A.inverse()).epsilonEquals(new Matrix3x3d(), 1e-14));
        expectTrue(A.inverse().multiply(A).epsilonEquals(new Matrix3x3d(), 1e-14));
    }

    @Test
    void SingularityDoesNotDependOnTheScale()
    {
        final Matrix3x3d singular = new Matrix3x3d(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0);

        expectTrue(A.multiply(1e-80).isInvertible());
        expectFalse(singular.multiply(1e+80).isInvertible());
        expectFalse(Matrix3x3d.zeroMatrix().isInvertible());
        expectThrow(MatrixSingularException.class, () -> singular.inverse());
    }

    @Test
    void EpsilonEquals()
    {
        expectTrue(A.epsilonEquals(A.withVal(1, 1, 5.001), 0.01));
        expectFalse(A.epsilonEquals(A.withVal(1, 1, 5.1), 0.01));
    }
}
