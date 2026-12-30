#ifndef __STRATEGIES__
#define __STRATEGIES__

#include "vsdk/toolkit/mathCore/linealAlgebra/MatrixNxM.h"
class DeterminantStrategy {
public:
    virtual ~DeterminantStrategy() {}
    /// BORROW (return): string constant; never deleted by the caller.
    virtual const char* id() const = 0;
    virtual double determinant(const MatrixNxM& matrix) const = 0;
};

class InverseStrategy {
public:
    virtual ~InverseStrategy() {}
    /// BORROW (return): string constant; never deleted by the caller.
    virtual const char* id() const = 0;
    virtual MatrixNxM inverse(const MatrixNxM& matrix) const = 0;
};

class NaiveCofactorCpuStrategy : public DeterminantStrategy, public InverseStrategy {
public:
    /// BORROW (return): string constant; never deleted by the caller.
    virtual const char* id() const;
    virtual double determinant(const MatrixNxM& matrix) const;
    virtual MatrixNxM inverse(const MatrixNxM& matrix) const;
};

class LuCpuStrategy : public DeterminantStrategy, public InverseStrategy {
public:
    /// BORROW (return): string constant; never deleted by the caller.
    virtual const char* id() const;
    virtual double determinant(const MatrixNxM& matrix) const;
    virtual MatrixNxM inverse(const MatrixNxM& matrix) const;
};

class GaussCpuStrategy : public DeterminantStrategy, public InverseStrategy {
public:
    /// BORROW (return): string constant; never deleted by the caller.
    virtual const char* id() const;
    virtual double determinant(const MatrixNxM& matrix) const;
    virtual MatrixNxM inverse(const MatrixNxM& matrix) const;
};

enum ComputeStrategy {
    NAIVE_COFACTOR_CPU,
    LU_CPU,
    GAUSS_CPU
};

#endif
