#ifndef __MATRIX_NX_M__
#define __MATRIX_NX_M__
#include "java/lang/String.h"
class MatrixNxM {
private:
    int numRows_;
    int numColumns_;
    /// OWN: deleted in `MatrixNxM::operator=`, `MatrixNxM::~MatrixNxM`; a move hands it over.
    double* m_;

    inline int index(int row, int column) const { return row * numColumns_ + column; }
    [[noreturn]] static void throwInvalidPosition();

public:
    MatrixNxM(int n, int m);

    /**
    Matrix of n rows and m columns with a copy of the n * m values, given row
    by row
    */
    MatrixNxM(int n, int m, const double* values);
    MatrixNxM(const MatrixNxM& other);
    ~MatrixNxM();
    MatrixNxM& operator=(const MatrixNxM& other);

    /**
    A moved matrix has no values: it can only be assigned or destroyed
    */
    MatrixNxM(MatrixNxM&& other) noexcept;
    MatrixNxM& operator=(MatrixNxM&& other) noexcept;

    static MatrixNxM copyOf(const MatrixNxM& other);

    MatrixNxM identity() const;
    int getNumRows() const;
    int getNumColumns() const;
    inline double getVal(int row, int column) const
    {
        if ( row < 0 || row >= numRows_ || column < 0 || column >= numColumns_ ) {
            throwInvalidPosition();
        }
        return m_[index(row, column)];
    }
    MatrixNxM withVal(int row, int column, double val) const;

    MatrixNxM inverse() const;
    MatrixNxM cofactors() const;
    MatrixNxM transpose() const;
    MatrixNxM multiply(double a) const;
    MatrixNxM multiply(const MatrixNxM& other) const;
    MatrixNxM buildMinor(int row, int column) const;
    double determinant() const;
    /// OWN (return): new object; the caller deletes it.
    java::String* toString() const;

    bool epsilonEquals(const MatrixNxM& other) const;
    bool epsilonEquals(const MatrixNxM& other, double epsilon) const;

    bool operator==(const MatrixNxM& other) const;
    bool equals(const MatrixNxM& other) const { return (*this) == other; }
    int hashCode() const;
};


#endif
