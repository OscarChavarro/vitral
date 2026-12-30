#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix3x3d.h"

#include <math.h>

#include "vsdk/toolkit/common/Cpp98Support.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixExceptions.h"

static const double SINGULARITY_TOLERANCE = 1e-15;

Matrix3x3d Matrix3x3d::axisRotation(double angle, const Vector3Dd& axis)
{
    const Vector3Dd v = axis.normalizedFast();
    const double a = v.x();
    const double b = v.y();
    const double c = v.z();
    const double cosine = cos(angle);
    const double sine = sin(angle);
    const double t = 1.0 - cosine;
    const double a2 = a * a;
    const double b2 = b * b;
    const double c2 = c * c;
    const double ab = a * b;
    const double ac = a * c;
    const double bc = b * c;

    return Matrix3x3d(
        1.0 + t * (-(b2 + c2)), t * ab - sine * c, t * ac + sine * b,
        t * ab + sine * c, 1.0 + t * (-(a2 + c2)), t * bc - sine * a,
        t * ac - sine * b, t * bc + sine * a, 1.0 + t * (-(a2 + b2)));
}

/**
The determinant is compared with its Hadamard bounds (the product of the
lengths of the rows, and the one of the columns), so the scale of the matrix
does not matter, as in Matrix4x4d
*/
BOOLEAN Matrix3x3d::isInvertible() const
{
    const double rowBound = getRow(0).length() * getRow(1).length() * getRow(2).length();
    const double columnBound = getColumn(0).length() * getColumn(1).length() * getColumn(2).length();
    const double bound = rowBound < columnBound ? rowBound : columnBound;
    return Cpp98Support::abs(determinant()) > SINGULARITY_TOLERANCE * bound;
}

Matrix3x3d Matrix3x3d::inverse() const
{
    if ( !isInvertible() ) {
        throw MatrixSingularException("Trying to invert a matrix with zero determinant");
    }

    // The adjugate matrix, divided by the determinant
    const Matrix3x3d adjugate(
        m_[1][1] * m_[2][2] - m_[1][2] * m_[2][1],
        m_[0][2] * m_[2][1] - m_[0][1] * m_[2][2],
        m_[0][1] * m_[1][2] - m_[0][2] * m_[1][1],
        m_[1][2] * m_[2][0] - m_[1][0] * m_[2][2],
        m_[0][0] * m_[2][2] - m_[0][2] * m_[2][0],
        m_[0][2] * m_[1][0] - m_[0][0] * m_[1][2],
        m_[1][0] * m_[2][1] - m_[1][1] * m_[2][0],
        m_[0][1] * m_[2][0] - m_[0][0] * m_[2][1],
        m_[0][0] * m_[1][1] - m_[0][1] * m_[1][0]);
    const double d =
        m_[0][0] * adjugate.m_[0][0] + m_[0][1] * adjugate.m_[1][0] + m_[0][2] * adjugate.m_[2][0];
    return adjugate.multiply(1.0 / d);
}

BOOLEAN Matrix3x3d::epsilonEquals(const Matrix3x3d& other, double epsilon) const
{
    for ( int i = 0; i < 3; ++i ) {
        for ( int j = 0; j < 3; ++j ) {
            if ( !(Cpp98Support::abs(m_[i][j] - other.m_[i][j]) <= epsilon) ) return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN Matrix3x3d::operator==(const Matrix3x3d& other) const
{
    for ( int i = 0; i < 3; ++i ) {
        for ( int j = 0; j < 3; ++j ) {
            if ( m_[i][j] != other.m_[i][j] ) return FALSE;
        }
    }
    return TRUE;
}
