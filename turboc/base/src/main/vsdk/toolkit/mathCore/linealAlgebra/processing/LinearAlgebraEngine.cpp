#include <math.h>

#include "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixExceptions.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/processing/LinearAlgebraEngine.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
static void requireSquare(const MatrixNxM& matrix)
{
    if ( matrix.getNumRows() != matrix.getNumColumns() ) {
        throw MatrixNotSquareException("Matrix must be square");
    }
}

/// OWN (return): new array of rows; the caller releases each row and the array with `delete[]`.
static double** allocSquare(int n)
{
    /// OWN: returned to the caller.
    double** a = new double*[n];
    for ( int i = 0; i < n; ++i ) {
        a[i] = new double[n];
        for ( int j = 0; j < n; ++j ) a[i][j] = 0.0;
    }
    return a;
}

/// OWN: `a`: array of rows; its rows and itself deleted in this function.
static void freeSquare(double** a, int n)
{
    for ( int i = 0; i < n; ++i ) delete[] a[i];
    delete[] a;
}

/// OWN (return): new array of rows; the caller releases each row and the array with `delete[]`.
static double** toArraySquare(const MatrixNxM& matrix)
{
    int n = matrix.getNumRows();
    /// OWN: returned to the caller.
    double** a = allocSquare(n);
    for ( int i = 0; i < n; ++i ) {
        for ( int j = 0; j < n; ++j ) {
            a[i][j] = matrix.getVal(i, j);
        }
    }
    return a;
}

/**
Largest magnitude of each column, the reference to decide if a pivot of that
column is zero regardless of the scale of the matrix.
*/
/// BORROW: `aRef`: valid during the call; never deleted here.
/// OWN (return): new array; the caller releases it with `delete[]`.
static double* columnScales(double** aRef, int n)
{
    /// OWN: returned to the caller.
    double* scales = new double[n];
    for ( int j = 0; j < n; ++j ) {
        scales[j] = 0.0;
        for ( int i = 0; i < n; ++i ) {
            double v = Cpp98Support::abs(aRef[i][j]);
            if ( v > scales[j] ) scales[j] = v;
        }
    }
    return scales;
}

static BOOLEAN isNullPivot(double pivot, double columnScale)
{
    const double SINGULARITY_TOLERANCE = 1e-14;
    return !(Cpp98Support::abs(pivot) > SINGULARITY_TOLERANCE * columnScale);
}

/**
The determinant is compared with its Hadamard bounds (the product of the
lengths of the rows, and the one of the columns), so the scale of the matrix
does not matter.
*/
/// BORROW: `aRef`: valid during the call; never deleted here.
static BOOLEAN isSingular(double** aRef, int n, double determinant)
{
    const double SINGULARITY_TOLERANCE = 1e-15;
    double rowBound = 1.0;
    double columnBound = 1.0;
    for ( int i = 0; i < n; ++i ) {
        double rowSum = 0.0;
        double columnSum = 0.0;
        for ( int j = 0; j < n; ++j ) {
            rowSum += aRef[i][j] * aRef[i][j];
            columnSum += aRef[j][i] * aRef[j][i];
        }
        rowBound *= sqrt(rowSum);
        columnBound *= sqrt(columnSum);
    }
    double bound = rowBound < columnBound ? rowBound : columnBound;
    return !(Cpp98Support::abs(determinant) > SINGULARITY_TOLERANCE * bound);
}

/// BORROW: `matrixRef`: valid during the call; never deleted here.
static double determinantRecursive(double** matrixRef, int n)
{
    if ( n == 1 ) return matrixRef[0][0];
    if ( n == 2 ) return matrixRef[0][0] * matrixRef[1][1] - matrixRef[0][1] * matrixRef[1][0];

    double accum = 0.0;
    for ( int col = 0; col < n; ++col ) {
        /// OWN: deleted in this function.
        double** minor = allocSquare(n - 1);
        for ( int i = 1; i < n; ++i ) {
            for ( int j = 0, mj = 0; j < n; ++j ) {
                if ( j == col ) continue;
                minor[i - 1][mj++] = matrixRef[i][j];
            }
        }
        double sign = ((col % 2) == 0) ? 1.0 : -1.0;
        accum += sign * matrixRef[0][col] * determinantRecursive(minor, n - 1);
        freeSquare(minor, n - 1);
    }
    return accum;
}

const char* NaiveCofactorCpuStrategy::id() const { return "naive-cofactor-cpu"; }

double NaiveCofactorCpuStrategy::determinant(const MatrixNxM& matrix) const
{
    requireSquare(matrix);
    int n = matrix.getNumRows();
    /// OWN: deleted in this function.
    double** a = toArraySquare(matrix);
    double d = determinantRecursive(a, n);
    freeSquare(a, n);
    return d;
}

MatrixNxM NaiveCofactorCpuStrategy::inverse(const MatrixNxM& matrix) const
{
    requireSquare(matrix);
    int n = matrix.getNumRows();
    /// OWN: deleted in this function.
    double** source = toArraySquare(matrix);
    double det = determinantRecursive(source, n);
    if ( isSingular(source, n, det) ) {
        freeSquare(source, n);
        throw MatrixSingularException("Trying to invert a matrix with zero determinant");
    }

    MatrixNxM out(n, n);
    if ( n == 1 ) {
        freeSquare(source, n);
        return out.withVal(0, 0, 1.0 / det);
    }
    for ( int row = 0; row < n; ++row ) {
        for ( int col = 0; col < n; ++col ) {
            /// OWN: deleted in this function.
            double** minor = allocSquare(n - 1);
            for ( int i = 0, mi = 0; i < n; ++i ) {
                if ( i == row ) continue;
                for ( int j = 0, mj = 0; j < n; ++j ) {
                    if ( j == col ) continue;
                    minor[mi][mj++] = source[i][j];
                }
                mi++;
            }
            double sign = ((row + col) % 2 == 0) ? 1.0 : -1.0;
            double cofactor = sign * determinantRecursive(minor, n - 1);
            out = out.withVal(col, row, cofactor / det);
            freeSquare(minor, n - 1);
        }
    }

    freeSquare(source, n);
    return out;
}

const char* LuCpuStrategy::id() const { return "lu-cpu"; }

double LuCpuStrategy::determinant(const MatrixNxM& matrix) const
{
    requireSquare(matrix);
    int n = matrix.getNumRows();
    /// OWN: deleted in this function.
    double** lu = toArraySquare(matrix);
    /// OWN: deleted in this function.
    double* scales = columnScales(lu, n);
    int pivSign = 1;

    for ( int k = 0; k < n; ++k ) {
        int p = k;
        double max = Cpp98Support::abs(lu[k][k]);
        int i;
        for ( i = k + 1; i < n; ++i ) {
            double v = Cpp98Support::abs(lu[i][k]);
            if ( v > max ) { max = v; p = i; }
        }
        if ( isNullPivot(max, scales[k]) ) {
            freeSquare(lu, n);
            delete[] scales;
            return 0.0;
        }
        if ( p != k ) {
            /// BORROW: element of `lu`; valid in this function; never deleted here.
            double* tmpRef = lu[p];
            lu[p] = lu[k];
            lu[k] = tmpRef;
            pivSign = -pivSign;
        }

        for ( i = k + 1; i < n; ++i ) {
            lu[i][k] /= lu[k][k];
            for ( int j = k + 1; j < n; ++j ) lu[i][j] -= lu[i][k] * lu[k][j];
        }
    }

    double det = pivSign;
    for ( int i = 0; i < n; ++i ) det *= lu[i][i];
    freeSquare(lu, n);
    delete[] scales;
    return det;
}

MatrixNxM LuCpuStrategy::inverse(const MatrixNxM& matrix) const
{
    GaussCpuStrategy g;
    return g.inverse(matrix);
}

const char* GaussCpuStrategy::id() const { return "gauss-cpu"; }

double GaussCpuStrategy::determinant(const MatrixNxM& matrix) const
{
    requireSquare(matrix);
    int n = matrix.getNumRows();
    /// OWN: deleted in this function.
    double** a = toArraySquare(matrix);
    /// OWN: deleted in this function.
    double* scales = columnScales(a, n);
    int sign = 1;

    for ( int k = 0; k < n; ++k ) {
        int pivot = k;
        double max = Cpp98Support::abs(a[k][k]);
        int i;
        for ( i = k + 1; i < n; ++i ) {
            double candidate = Cpp98Support::abs(a[i][k]);
            if ( candidate > max ) { max = candidate; pivot = i; }
        }
        if ( isNullPivot(max, scales[k]) ) {
            freeSquare(a, n);
            delete[] scales;
            return 0.0;
        }

        if ( pivot != k ) {
            /// BORROW: element of `a`; valid in this function; never deleted here.
            double* tmpRef = a[pivot];
            a[pivot] = a[k];
            a[k] = tmpRef;
            sign = -sign;
        }

        for ( i = k + 1; i < n; ++i ) {
            double factor = a[i][k] / a[k][k];
            for ( int j = k + 1; j < n; ++j ) a[i][j] -= factor * a[k][j];
            a[i][k] = 0.0;
        }
    }

    double det = sign;
    for ( int i = 0; i < n; ++i ) det *= a[i][i];
    freeSquare(a, n);
    delete[] scales;
    return det;
}

MatrixNxM GaussCpuStrategy::inverse(const MatrixNxM& matrix) const
{
    requireSquare(matrix);
    int n = matrix.getNumRows();
    /// OWN: deleted in this function.
    double** a = toArraySquare(matrix);
    /// OWN: deleted in this function.
    double* scales = columnScales(a, n);
    /// OWN: deleted in this function.
    double** inv = allocSquare(n);
    int i;
    for ( i = 0; i < n; ++i ) inv[i][i] = 1.0;

    for ( int col = 0; col < n; ++col ) {
        int pivot = col;
        double max = Cpp98Support::abs(a[col][col]);
        for ( i = col + 1; i < n; ++i ) {
            double candidate = Cpp98Support::abs(a[i][col]);
            if ( candidate > max ) { max = candidate; pivot = i; }
        }

        if ( isNullPivot(max, scales[col]) ) {
            freeSquare(a, n);
            delete[] scales;
            freeSquare(inv, n);
            throw MatrixSingularException("Matrix is singular during Gauss-Jordan elimination");
        }

        if ( pivot != col ) {
            /// BORROW: element of `a`, element of `inv`; valid in this function; never deleted
            /// here.
            double* tmpRef = a[pivot]; a[pivot] = a[col]; a[col] = tmpRef;
            tmpRef = inv[pivot]; inv[pivot] = inv[col]; inv[col] = tmpRef;
        }

        double pivotValue = a[col][col];
        for ( int j = 0; j < n; ++j ) {
            a[col][j] /= pivotValue;
            inv[col][j] /= pivotValue;
        }

        for ( int row = 0; row < n; ++row ) {
            if ( row == col ) continue;
            double factor = a[row][col];
            for ( int j = 0; j < n; ++j ) {
                a[row][j] -= factor * a[col][j];
                inv[row][j] -= factor * inv[col][j];
            }
        }
    }

    MatrixNxM out(n, n);
    for ( i = 0; i < n; ++i ) {
        for ( int j = 0; j < n; ++j ) {
            out = out.withVal(i, j, inv[i][j]);
        }
    }

    freeSquare(a, n);
    delete[] scales;
    freeSquare(inv, n);
    return out;
}

LinearAlgebraEngine::LinearAlgebraEngine(ComputeStrategy strategy)
    : strategy(strategy)
{
}

LinearAlgebraEngine LinearAlgebraEngine::defaultEngine()
{
    return LinearAlgebraEngine(LU_CPU);
}

LinearAlgebraEngine LinearAlgebraEngine::fromStrategy(ComputeStrategy strategy)
{
    return LinearAlgebraEngine(strategy);
}

double LinearAlgebraEngine::determinant(const MatrixNxM& m) const
{
    switch ( strategy ) {
        case NAIVE_COFACTOR_CPU: {
            NaiveCofactorCpuStrategy s;
            return s.determinant(m);
        }
        case LU_CPU: {
            LuCpuStrategy s;
            return s.determinant(m);
        }
        case GAUSS_CPU: {
            GaussCpuStrategy s;
            return s.determinant(m);
        }
    }
    return determinantDefault(m);
}

MatrixNxM LinearAlgebraEngine::inverse(const MatrixNxM& m) const
{
    switch ( strategy ) {
        case NAIVE_COFACTOR_CPU: {
            NaiveCofactorCpuStrategy s;
            return s.inverse(m);
        }
        case LU_CPU: {
            LuCpuStrategy s;
            return s.inverse(m);
        }
        case GAUSS_CPU: {
            GaussCpuStrategy s;
            return s.inverse(m);
        }
    }
    return inverseDefault(m);
}

double LinearAlgebraEngine::determinantDefault(const MatrixNxM& m)
{
    return defaultEngine().determinant(m);
}

MatrixNxM LinearAlgebraEngine::inverseDefault(const MatrixNxM& m)
{
    return defaultEngine().inverse(m);
}
