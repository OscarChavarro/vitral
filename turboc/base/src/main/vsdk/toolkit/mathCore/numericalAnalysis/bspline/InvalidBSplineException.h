#ifndef __INVALID_B_SPLINE_EXCEPTION__
#define __INVALID_B_SPLINE_EXCEPTION__

#include "java/lang/IllegalArgumentException.h"

/** The degree, the knots, the multiplicities, the poles or the weights do not define a B-spline. */
class InvalidBSplineException : public IllegalArgumentException {
public:
    InvalidBSplineException() : IllegalArgumentException() {}
    InvalidBSplineException(const String& message) : IllegalArgumentException(message) {}
    virtual ~InvalidBSplineException() {}
};

#endif
