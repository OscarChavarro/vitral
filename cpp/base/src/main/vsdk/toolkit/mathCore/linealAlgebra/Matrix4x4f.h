#ifndef __MATRIX_4_X_4_F__
#define __MATRIX_4_X_4_F__


#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaternionf.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.h"

/**
Single precision 4x4 matrix: the sixteen values are floats and every
operation computes in float. Sums of products run from the first term to the
last (a0 * b0 + a1 * b1 + a2 * b2 + a3 * b3), so the results do not depend on
an accumulator starting at zero
*/
class Matrix4x4f {
    float m_[4][4];

public:
    Matrix4x4f();
    Matrix4x4f(const Matrix4x4f& other);
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    explicit Matrix4x4f(const float valuesRef[4][4]);
    Matrix4x4f& operator=(const Matrix4x4f& other);

    static Matrix4x4f copyOf(const Matrix4x4f& other) { return Matrix4x4f(other); }
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    static Matrix4x4f copyOf(const float valuesRef[4][4]) { return Matrix4x4f(valuesRef); }
    static Matrix4x4f identityMatrix() { return Matrix4x4f(); }

    /**
    The rigid transformation that turns by a quaternion of length 1 and then
    moves to the translation. It is the same as importFromQuaternion followed
    by withTranslation, in one step and without leaving float
    */
    static Matrix4x4f fromQuaternion(const Quaternionf& q, const Vector3Df& translation);

    Matrix4x4f identity() const { return identityMatrix(); }
    float get(int row, int col) const { return m_[row][col]; }
    /// OWN (return): new array of rows; the caller releases each row and the array with `delete[]`.
    float** toArrayCopy() const;
    Matrix4x4f withVal(int row, int col, float val) const;
    Matrix4x4f withoutTranslation() const;
    Vector3Df extractTranslation() const;
    Matrix4x4f withTranslation(const Vector3Df& t) const;

    Matrix4x4f orthogonalProjection(float l, float r, float d, float u, float n, float f) const;
    Matrix4x4f canonicalPerspectiveProjection() const;
    Matrix4x4f frustumProjection(float l, float r, float d, float u, float n, float f) const;

    Matrix4x4f translation(float x, float y, float z) const;
    Matrix4x4f scale(float sx, float sy, float sz) const;
    Matrix4x4f scale(const Vector3Df& s) const { return scale(s.x(), s.y(), s.z()); }
    Matrix4x4f translation(const Vector3Df& t) const { return translation(t.x(), t.y(), t.z()); }

    Matrix4x4f eulerAnglesRotation(float yaw, float pitch, float roll) const;
    Matrix4x4f axisRotation(float angle, const Vector3Df& axis) const;
    Matrix4x4f axisRotation(float angle, float x, float y, float z) const;

    Matrix4x4f inverse() const;
    Matrix4x4f invert() const;
    Matrix4x4f cofactors() const;
    Matrix4x4f transpose() const;

    Matrix4x4f multiply(float a) const;

    /**
    Transforms a point: the product with (x, y, z, 1), divided by the
    resulting w unless w is within VSDK::EPSILON of zero
    */
    Vector3Df multiply(const Vector3Df& e) const;

    /// Defined here so that loops over many vertices can have it inlined
    inline Vector4Df multiply(const Vector4Df& e) const {
        const float ex = e.x();
        const float ey = e.y();
        const float ez = e.z();
        const float ew = e.w();
        return Vector4Df(
            m_[0][0] * ex + m_[0][1] * ey + m_[0][2] * ez + m_[0][3] * ew,
            m_[1][0] * ex + m_[1][1] * ey + m_[1][2] * ez + m_[1][3] * ew,
            m_[2][0] * ex + m_[2][1] * ey + m_[2][2] * ez + m_[2][3] * ew,
            m_[3][0] * ex + m_[3][1] * ey + m_[3][2] * ez + m_[3][3] * ew
        );
    }

    Matrix4x4f multiply(const Matrix4x4f& second) const;
    float determinant() const;
    /// OWN (return): new object; the caller deletes it.
    java::String* toString() const;
    /// OWN (return): new array; the caller releases it with `delete[]`.
    double* exportToDoubleArrayRowOrder() const;
    /// OWN (return): new array; the caller releases it with `delete[]`.
    float* exportToFloatArrayRowOrder() const;
    /// OWN (return): new array; the caller releases it with `delete[]`.
    double* exportToDoubleArrayColumnOrder() const;
    /// OWN (return): new array; the caller releases it with `delete[]`.
    float* exportToFloatArrayColumnOrder() const;

    Quaterniond exportToQuaternion() const;
    Matrix4x4f importFromQuaternion(const Quaterniond& q) const;

    float obtainEulerYawAngle() const;
    float obtainEulerPitchAngle() const;
    float obtainEulerRollAngle() const;

    bool epsilonEquals(const Matrix4x4f& other) const { return epsilonEquals(other, 1e-6f); }
    bool epsilonEquals(const Matrix4x4f& other, float eps) const;

    bool operator==(const Matrix4x4f& other) const;
    bool equals(const Matrix4x4f& other) const { return (*this) == other; }
    int hashCode() const;
};


#endif
