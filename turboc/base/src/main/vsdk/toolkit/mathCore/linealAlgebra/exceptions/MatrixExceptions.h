#ifndef __MATRIX_EXCEPTIONS__
#define __MATRIX_EXCEPTIONS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/ArithmeticException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/String.h"

class MatrixDimensionMismatchException : public IllegalArgumentException {
public:
    explicit MatrixDimensionMismatchException(const String& message) : IllegalArgumentException(message) {}
};

class MatrixIndexOutOfBoundsException : public IndexOutOfBoundsException {
public:
    explicit MatrixIndexOutOfBoundsException(const String& message) : IndexOutOfBoundsException(message) {}
};

class MatrixNotSquareException : public IllegalArgumentException {
public:
    explicit MatrixNotSquareException(const String& message) : IllegalArgumentException(message) {}
};

class MatrixSingularException : public ArithmeticException {
public:
    explicit MatrixSingularException(const String& message) : ArithmeticException(message) {}
};

#endif
