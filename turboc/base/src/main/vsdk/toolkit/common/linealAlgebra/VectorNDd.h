#ifndef __VECTOR_ND_D__
#define __VECTOR_ND_D__
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
Vector of N components, where N is only known when the program runs: unknowns
of a system of equations, a gradient, the parameters of a function. It is the
vector of `MatrixNxM`, and it is neither a row nor a column. It is immutable,
and its components are counted from 0. When N is 2, 3 or 4, use `Vector2Dd`,
`Vector3Dd` or `Vector4Dd`.
*/
class VectorNDd {
private:
    int numComponents_;
    /// OWN: deleted in `VectorNDd::operator=`, `VectorNDd::~VectorNDd`.
    double* components_;

    static void throwInvalidPosition();
    void validateSameSize(const VectorNDd& other) const;

public:
    /**
    Vector of n components, all of them 0
    */
    explicit VectorNDd(int n);

    /**
    Vector with a copy of the n values
    */
    VectorNDd(int n, const double* values);
    VectorNDd(const VectorNDd& other);
    ~VectorNDd();
    VectorNDd& operator=(const VectorNDd& other);

    static VectorNDd copyOf(const VectorNDd& other);

    int getNumComponents() const { return numComponents_; }
    double getVal(int i) const;
    VectorNDd withVal(int i, double val) const;

    VectorNDd add(const VectorNDd& other) const;
    VectorNDd subtract(const VectorNDd& other) const;
    VectorNDd multiply(double a) const;
    double dotProduct(const VectorNDd& other) const;
    double length() const;
    double lengthSquared() const;

    /**
    @return this vector with length 1, or the same vector if its length is
    not greater than VSDK::EPSILON
    */
    VectorNDd normalized() const;

    /// OWN (return): new object; the caller deletes it.
    String* toString() const;

    BOOLEAN epsilonEquals(const VectorNDd& other) const;
    BOOLEAN epsilonEquals(const VectorNDd& other, double epsilon) const;

    BOOLEAN operator==(const VectorNDd& other) const;
    BOOLEAN equals(const VectorNDd& other) const { return (*this) == other; }
    int hashCode() const;
};

/** Equality of the elements of ArrayList (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const VectorNDd &a, const VectorNDd &b)
{
    return a == b;
}


#endif
