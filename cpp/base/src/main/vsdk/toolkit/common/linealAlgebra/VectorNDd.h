#ifndef __VECTOR_ND_D__
#define __VECTOR_ND_D__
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
    /// OWN: deleted in `VectorNDd::operator=`, `VectorNDd::~VectorNDd`; a move hands it over.
    double* components_;

    [[noreturn]] static void throwInvalidPosition();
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

    /**
    A moved vector has no values: it can only be assigned or destroyed
    */
    VectorNDd(VectorNDd&& other) noexcept;
    VectorNDd& operator=(VectorNDd&& other) noexcept;

    static VectorNDd copyOf(const VectorNDd& other);

    inline int getNumComponents() const { return numComponents_; }
    inline double getVal(int i) const
    {
        if ( i < 0 || i >= numComponents_ ) {
            throwInvalidPosition();
        }
        return components_[i];
    }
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
    java::String* toString() const;

    bool epsilonEquals(const VectorNDd& other) const;
    bool epsilonEquals(const VectorNDd& other, double epsilon) const;

    bool operator==(const VectorNDd& other) const;
    bool equals(const VectorNDd& other) const { return (*this) == other; }
    int hashCode() const;
};


#endif
