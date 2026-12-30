package vsdk.toolkit.mathCore.linealAlgebra;

import java.io.Serial;
import vsdk.toolkit.common.FundamentalEntity;
import vsdk.toolkit.mathCore.linealAlgebra.exceptions.MatrixSingularException;

/**
Double precision 3x3 matrix M, applied to vectors as columns, v' = M v:

|x'|   |m00  m01  m02|   |x|
|y'| = |m10  m11  m12| * |y|
|z'|   |m20  m21  m22|   |z|

It is a linear map alone: it has no translation, and no scale factor apart
from its values. Immutable; rows and columns are counted from 0
*/
public final class Matrix3x3d extends FundamentalEntity {
    @Serial
    private static final long serialVersionUID = 20261227L;

    private static final double SINGULARITY_TOLERANCE = 1e-15;

    private final double[][] m;

    /**
    The identity
    */
    public Matrix3x3d() {
        this(1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0);
    }

    public Matrix3x3d(
        double m00, double m01, double m02,
        double m10, double m11, double m12,
        double m20, double m21, double m22) {
        this.m = new double[][] {{m00, m01, m02}, {m10, m11, m12}, {m20, m21, m22}};
    }

    public Matrix3x3d(Matrix3x3d other) {
        this(
            other.m[0][0], other.m[0][1], other.m[0][2],
            other.m[1][0], other.m[1][1], other.m[1][2],
            other.m[2][0], other.m[2][1], other.m[2][2]);
    }

    public static Matrix3x3d identityMatrix() {
        return new Matrix3x3d();
    }

    public static Matrix3x3d zeroMatrix() {
        return Matrix3x3d.diagonal(0.0, 0.0, 0.0);
    }

    public static Matrix3x3d diagonal(double x, double y, double z) {
        return new Matrix3x3d(x, 0.0, 0.0, 0.0, y, 0.0, 0.0, 0.0, z);
    }

    public static Matrix3x3d fromColumns(Vector3Dd a, Vector3Dd b, Vector3Dd c) {
        return new Matrix3x3d(a.x(), b.x(), c.x(), a.y(), b.y(), c.y(), a.z(), b.z(), c.z());
    }

    public static Matrix3x3d fromRows(Vector3Dd a, Vector3Dd b, Vector3Dd c) {
        return new Matrix3x3d(a.x(), a.y(), a.z(), b.x(), b.y(), b.z(), c.x(), c.y(), c.z());
    }

    /**
    The skew-symmetric matrix K of v: K w is the cross product of v and w
    */
    public static Matrix3x3d crossProductMatrix(Vector3Dd v) {
        return new Matrix3x3d(0.0, -v.z(), v.y(), v.z(), 0.0, -v.x(), -v.y(), v.x(), 0.0);
    }

    /**
    The symmetric matrix v v^T: applied to w it gives v scaled by the dot
    product of v and w
    */
    public static Matrix3x3d outerProduct(Vector3Dd v) {
        final double xy = v.x() * v.y();
        final double xz = v.x() * v.z();
        final double yz = v.y() * v.z();
        return new Matrix3x3d(v.x() * v.x(), xy, xz, xy, v.y() * v.y(), yz, xz, yz, v.z() * v.z());
    }

    /**
    The rotation of `angle` radians around the axis, which can have any length
    but 0, by the formula of Rodrigues: R = I + sin(angle) K + (1 - cos(angle)) K^2,
    where K is the cross product matrix of the normalized axis
    */
    public static Matrix3x3d axisRotation(double angle, Vector3Dd axis) {
        final Vector3Dd v = axis.normalizedFast();
        final double a = v.x();
        final double b = v.y();
        final double c = v.z();
        final double cosine = Math.cos(angle);
        final double sine = Math.sin(angle);
        final double t = 1.0 - cosine;
        final double a2 = a * a;
        final double b2 = b * b;
        final double c2 = c * c;
        final double ab = a * b;
        final double ac = a * c;
        final double bc = b * c;

        return new Matrix3x3d(
            1.0 + t * (-(b2 + c2)), t * ab - sine * c, t * ac + sine * b,
            t * ab + sine * c, 1.0 + t * (-(a2 + c2)), t * bc - sine * a,
            t * ac - sine * b, t * bc + sine * a, 1.0 + t * (-(a2 + b2)));
    }

    public double get(int row, int col) {
        return m[row][col];
    }

    public Matrix3x3d withVal(int row, int col, double val) {
        final Matrix3x3d r = new Matrix3x3d(this);
        r.m[row][col] = val;
        return r;
    }

    public Vector3Dd getColumn(int col) {
        return new Vector3Dd(m[0][col], m[1][col], m[2][col]);
    }

    public Vector3Dd getRow(int row) {
        return new Vector3Dd(m[row][0], m[row][1], m[row][2]);
    }

    public Matrix3x3d add(Matrix3x3d other) {
        return new Matrix3x3d(
            m[0][0] + other.m[0][0], m[0][1] + other.m[0][1], m[0][2] + other.m[0][2],
            m[1][0] + other.m[1][0], m[1][1] + other.m[1][1], m[1][2] + other.m[1][2],
            m[2][0] + other.m[2][0], m[2][1] + other.m[2][1], m[2][2] + other.m[2][2]);
    }

    public Matrix3x3d subtract(Matrix3x3d other) {
        return new Matrix3x3d(
            m[0][0] - other.m[0][0], m[0][1] - other.m[0][1], m[0][2] - other.m[0][2],
            m[1][0] - other.m[1][0], m[1][1] - other.m[1][1], m[1][2] - other.m[1][2],
            m[2][0] - other.m[2][0], m[2][1] - other.m[2][1], m[2][2] - other.m[2][2]);
    }

    public Matrix3x3d multiply(double a) {
        return new Matrix3x3d(
            m[0][0] * a, m[0][1] * a, m[0][2] * a,
            m[1][0] * a, m[1][1] * a, m[1][2] * a,
            m[2][0] * a, m[2][1] * a, m[2][2] * a);
    }

    /**
    M v
    */
    public Vector3Dd multiply(Vector3Dd v) {
        return new Vector3Dd(
            m[0][0] * v.x() + m[0][1] * v.y() + m[0][2] * v.z(),
            m[1][0] * v.x() + m[1][1] * v.y() + m[1][2] * v.z(),
            m[2][0] * v.x() + m[2][1] * v.y() + m[2][2] * v.z());
    }

    /**
    The composition this(other(v))
    */
    public Matrix3x3d multiply(Matrix3x3d other) {
        return new Matrix3x3d(
            m[0][0] * other.m[0][0] + m[0][1] * other.m[1][0] + m[0][2] * other.m[2][0],
            m[0][0] * other.m[0][1] + m[0][1] * other.m[1][1] + m[0][2] * other.m[2][1],
            m[0][0] * other.m[0][2] + m[0][1] * other.m[1][2] + m[0][2] * other.m[2][2],
            m[1][0] * other.m[0][0] + m[1][1] * other.m[1][0] + m[1][2] * other.m[2][0],
            m[1][0] * other.m[0][1] + m[1][1] * other.m[1][1] + m[1][2] * other.m[2][1],
            m[1][0] * other.m[0][2] + m[1][1] * other.m[1][2] + m[1][2] * other.m[2][2],
            m[2][0] * other.m[0][0] + m[2][1] * other.m[1][0] + m[2][2] * other.m[2][0],
            m[2][0] * other.m[0][1] + m[2][1] * other.m[1][1] + m[2][2] * other.m[2][1],
            m[2][0] * other.m[0][2] + m[2][1] * other.m[1][2] + m[2][2] * other.m[2][2]);
    }

    public Matrix3x3d transpose() {
        return new Matrix3x3d(
            m[0][0], m[1][0], m[2][0],
            m[0][1], m[1][1], m[2][1],
            m[0][2], m[1][2], m[2][2]);
    }

    public double determinant() {
        return m[0][0] * (m[1][1] * m[2][2] - m[2][1] * m[1][2]) -
            m[0][1] * (m[1][0] * m[2][2] - m[2][0] * m[1][2]) +
            m[0][2] * (m[1][0] * m[2][1] - m[2][0] * m[1][1]);
    }

    /**
    The determinant is compared with its Hadamard bounds (the product of the
    lengths of the rows, and the one of the columns), so the scale of the matrix
    does not matter, as in Matrix4x4d
    */
    public boolean isInvertible() {
        final double rowBound = getRow(0).length() * getRow(1).length() * getRow(2).length();
        final double columnBound = getColumn(0).length() * getColumn(1).length() * getColumn(2).length();
        final double bound = rowBound < columnBound ? rowBound : columnBound;
        return Math.abs(determinant()) > Matrix3x3d.SINGULARITY_TOLERANCE * bound;
    }

    /**
    Throws MatrixSingularException when isInvertible() is false
    */
    public Matrix3x3d inverse() {
        if ( !isInvertible() ) {
            throw new MatrixSingularException("Trying to invert a matrix with zero determinant");
        }

        // The adjugate matrix, divided by the determinant
        final Matrix3x3d adjugate = new Matrix3x3d(
            m[1][1] * m[2][2] - m[1][2] * m[2][1],
            m[0][2] * m[2][1] - m[0][1] * m[2][2],
            m[0][1] * m[1][2] - m[0][2] * m[1][1],
            m[1][2] * m[2][0] - m[1][0] * m[2][2],
            m[0][0] * m[2][2] - m[0][2] * m[2][0],
            m[0][2] * m[1][0] - m[0][0] * m[1][2],
            m[1][0] * m[2][1] - m[1][1] * m[2][0],
            m[0][1] * m[2][0] - m[0][0] * m[2][1],
            m[0][0] * m[1][1] - m[0][1] * m[1][0]);
        final double d =
            m[0][0] * adjugate.m[0][0] + m[0][1] * adjugate.m[1][0] + m[0][2] * adjugate.m[2][0];
        return adjugate.multiply(1.0 / d);
    }

    public boolean epsilonEquals(Matrix3x3d other, double epsilon) {
        for ( int i = 0; i < 3; i++ ) {
            for ( int j = 0; j < 3; j++ ) {
                if ( !(Math.abs(m[i][j] - other.m[i][j]) <= epsilon) ) {
                    return false;
                }
            }
        }
        return true;
    }

    @Override
    public boolean equals(Object obj) {
        if ( this == obj ) {
            return true;
        }
        if ( !(obj instanceof Matrix3x3d other) ) {
            return false;
        }
        for ( int i = 0; i < 3; i++ ) {
            for ( int j = 0; j < 3; j++ ) {
                if ( m[i][j] != other.m[i][j] ) {
                    return false;
                }
            }
        }
        return true;
    }

    @Override
    public int hashCode() {
        int result = 0;
        for ( int i = 0; i < 3; i++ ) {
            for ( int j = 0; j < 3; j++ ) {
                result = 31 * result + Double.hashCode(m[i][j] + 0.0);
            }
        }
        return result;
    }
}
