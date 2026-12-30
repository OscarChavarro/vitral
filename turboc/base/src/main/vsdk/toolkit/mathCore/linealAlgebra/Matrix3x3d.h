#ifndef __MATRIX_3_X_3_D__
#define __MATRIX_3_X_3_D__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
Double precision 3x3 matrix M, applied to vectors as columns, v' = M v:

|x'|   |m00  m01  m02|   |x|
|y'| = |m10  m11  m12| * |y|
|z'|   |m20  m21  m22|   |z|

It is a linear map alone: it has no translation, and no scale factor apart
from its values. Immutable; rows and columns are counted from 0
*/
class Matrix3x3d {
    double m_[3][3];

  public:
    /**
    The identity
    */
    Matrix3x3d() {
        m_[0][0] = 1.0;
        m_[0][1] = 0.0;
        m_[0][2] = 0.0;
        m_[1][0] = 0.0;
        m_[1][1] = 1.0;
        m_[1][2] = 0.0;
        m_[2][0] = 0.0;
        m_[2][1] = 0.0;
        m_[2][2] = 1.0;
    }
    Matrix3x3d(
        double m00, double m01, double m02,
        double m10, double m11, double m12,
        double m20, double m21, double m22)
    {
        m_[0][0] = m00;
        m_[0][1] = m01;
        m_[0][2] = m02;
        m_[1][0] = m10;
        m_[1][1] = m11;
        m_[1][2] = m12;
        m_[2][0] = m20;
        m_[2][1] = m21;
        m_[2][2] = m22;
    }
    Matrix3x3d(const Matrix3x3d& other) {
        m_[0][0] = other.m_[0][0];
        m_[0][1] = other.m_[0][1];
        m_[0][2] = other.m_[0][2];
        m_[1][0] = other.m_[1][0];
        m_[1][1] = other.m_[1][1];
        m_[1][2] = other.m_[1][2];
        m_[2][0] = other.m_[2][0];
        m_[2][1] = other.m_[2][1];
        m_[2][2] = other.m_[2][2];
    }
    Matrix3x3d& operator=(const Matrix3x3d& other) {
        m_[0][0] = other.m_[0][0];
        m_[0][1] = other.m_[0][1];
        m_[0][2] = other.m_[0][2];
        m_[1][0] = other.m_[1][0];
        m_[1][1] = other.m_[1][1];
        m_[1][2] = other.m_[1][2];
        m_[2][0] = other.m_[2][0];
        m_[2][1] = other.m_[2][1];
        m_[2][2] = other.m_[2][2];
        return *this;
    }

    static Matrix3x3d identityMatrix() { return Matrix3x3d(); }
    static Matrix3x3d zeroMatrix() { return diagonal(0.0, 0.0, 0.0); }
    static Matrix3x3d diagonal(double x, double y, double z)
    {
        return Matrix3x3d(x, 0.0, 0.0, 0.0, y, 0.0, 0.0, 0.0, z);
    }
    static Matrix3x3d fromColumns(const Vector3Dd& a, const Vector3Dd& b, const Vector3Dd& c)
    {
        return Matrix3x3d(a.x(), b.x(), c.x(), a.y(), b.y(), c.y(), a.z(), b.z(), c.z());
    }
    static Matrix3x3d fromRows(const Vector3Dd& a, const Vector3Dd& b, const Vector3Dd& c)
    {
        return Matrix3x3d(a.x(), a.y(), a.z(), b.x(), b.y(), b.z(), c.x(), c.y(), c.z());
    }

    /**
    The skew-symmetric matrix K of v: K w is the cross product of v and w
    */
    static Matrix3x3d crossProductMatrix(const Vector3Dd& v)
    {
        return Matrix3x3d(0.0, -v.z(), v.y(), v.z(), 0.0, -v.x(), -v.y(), v.x(), 0.0);
    }

    /**
    The symmetric matrix v v^T: applied to w it gives v scaled by the dot
    product of v and w
    */
    static Matrix3x3d outerProduct(const Vector3Dd& v)
    {
        const double xy = v.x() * v.y();
        const double xz = v.x() * v.z();
        const double yz = v.y() * v.z();
        return Matrix3x3d(v.x() * v.x(), xy, xz, xy, v.y() * v.y(), yz, xz, yz, v.z() * v.z());
    }

    /**
    The rotation of `angle` radians around the axis, which can have any length
    but 0, by the formula of Rodrigues: R = I + sin(angle) K + (1 - cos(angle)) K^2,
    where K is the cross product matrix of the normalized axis
    */
    static Matrix3x3d axisRotation(double angle, const Vector3Dd& axis);

    double get(int row, int col) const { return m_[row][col]; }
    Matrix3x3d withVal(int row, int col, double val) const
    {
        Matrix3x3d r(*this);
        r.m_[row][col] = val;
        return r;
    }
    Vector3Dd getColumn(int col) const { return Vector3Dd(m_[0][col], m_[1][col], m_[2][col]); }
    Vector3Dd getRow(int row) const { return Vector3Dd(m_[row][0], m_[row][1], m_[row][2]); }

    Matrix3x3d add(const Matrix3x3d& other) const
    {
        return Matrix3x3d(
            m_[0][0] + other.m_[0][0], m_[0][1] + other.m_[0][1], m_[0][2] + other.m_[0][2],
            m_[1][0] + other.m_[1][0], m_[1][1] + other.m_[1][1], m_[1][2] + other.m_[1][2],
            m_[2][0] + other.m_[2][0], m_[2][1] + other.m_[2][1], m_[2][2] + other.m_[2][2]);
    }
    Matrix3x3d subtract(const Matrix3x3d& other) const
    {
        return Matrix3x3d(
            m_[0][0] - other.m_[0][0], m_[0][1] - other.m_[0][1], m_[0][2] - other.m_[0][2],
            m_[1][0] - other.m_[1][0], m_[1][1] - other.m_[1][1], m_[1][2] - other.m_[1][2],
            m_[2][0] - other.m_[2][0], m_[2][1] - other.m_[2][1], m_[2][2] - other.m_[2][2]);
    }
    Matrix3x3d multiply(double a) const
    {
        return Matrix3x3d(
            m_[0][0] * a, m_[0][1] * a, m_[0][2] * a,
            m_[1][0] * a, m_[1][1] * a, m_[1][2] * a,
            m_[2][0] * a, m_[2][1] * a, m_[2][2] * a);
    }

    /**
    M v
    */
    Vector3Dd multiply(const Vector3Dd& v) const
    {
        return Vector3Dd(
            m_[0][0] * v.x() + m_[0][1] * v.y() + m_[0][2] * v.z(),
            m_[1][0] * v.x() + m_[1][1] * v.y() + m_[1][2] * v.z(),
            m_[2][0] * v.x() + m_[2][1] * v.y() + m_[2][2] * v.z());
    }

    /**
    The composition this(other(v))
    */
    Matrix3x3d multiply(const Matrix3x3d& other) const
    {
        return Matrix3x3d(
            m_[0][0] * other.m_[0][0] + m_[0][1] * other.m_[1][0] + m_[0][2] * other.m_[2][0],
            m_[0][0] * other.m_[0][1] + m_[0][1] * other.m_[1][1] + m_[0][2] * other.m_[2][1],
            m_[0][0] * other.m_[0][2] + m_[0][1] * other.m_[1][2] + m_[0][2] * other.m_[2][2],
            m_[1][0] * other.m_[0][0] + m_[1][1] * other.m_[1][0] + m_[1][2] * other.m_[2][0],
            m_[1][0] * other.m_[0][1] + m_[1][1] * other.m_[1][1] + m_[1][2] * other.m_[2][1],
            m_[1][0] * other.m_[0][2] + m_[1][1] * other.m_[1][2] + m_[1][2] * other.m_[2][2],
            m_[2][0] * other.m_[0][0] + m_[2][1] * other.m_[1][0] + m_[2][2] * other.m_[2][0],
            m_[2][0] * other.m_[0][1] + m_[2][1] * other.m_[1][1] + m_[2][2] * other.m_[2][1],
            m_[2][0] * other.m_[0][2] + m_[2][1] * other.m_[1][2] + m_[2][2] * other.m_[2][2]);
    }

    Matrix3x3d transpose() const
    {
        return Matrix3x3d(
            m_[0][0], m_[1][0], m_[2][0],
            m_[0][1], m_[1][1], m_[2][1],
            m_[0][2], m_[1][2], m_[2][2]);
    }
    double determinant() const
    {
        return m_[0][0] * (m_[1][1] * m_[2][2] - m_[2][1] * m_[1][2])
             - m_[0][1] * (m_[1][0] * m_[2][2] - m_[2][0] * m_[1][2])
             + m_[0][2] * (m_[1][0] * m_[2][1] - m_[2][0] * m_[1][1]);
    }

    /**
    Throws MatrixSingularException when isInvertible() is false
    */
    Matrix3x3d inverse() const;
    BOOLEAN isInvertible() const;

    BOOLEAN epsilonEquals(const Matrix3x3d& other, double epsilon) const;
    BOOLEAN operator==(const Matrix3x3d& other) const;
    BOOLEAN equals(const Matrix3x3d& other) const { return (*this) == other; }
};

#endif
