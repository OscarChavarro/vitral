#ifndef __MATRIX_EXCEPTIONS__
#define __MATRIX_EXCEPTIONS__

#include "java/lang/ArithmeticException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/String.h"

class MatrixDimensionMismatchException : public java::IllegalArgumentException {
public:
    explicit MatrixDimensionMismatchException(const java::String& message) : java::IllegalArgumentException(message) {}
};

class MatrixIndexOutOfBoundsException : public java::IndexOutOfBoundsException {
public:
    explicit MatrixIndexOutOfBoundsException(const java::String& message) : java::IndexOutOfBoundsException(message) {}
};

class MatrixNotSquareException : public java::IllegalArgumentException {
public:
    explicit MatrixNotSquareException(const java::String& message) : java::IllegalArgumentException(message) {}
};

class MatrixSingularException : public java::ArithmeticException {
public:
    explicit MatrixSingularException(const java::String& message) : java::ArithmeticException(message) {}
};

#endif
