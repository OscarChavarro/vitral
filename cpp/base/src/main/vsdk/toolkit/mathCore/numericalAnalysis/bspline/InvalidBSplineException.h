#ifndef __INVALID_B_SPLINE_EXCEPTION__
#define __INVALID_B_SPLINE_EXCEPTION__

#include "java/lang/IllegalArgumentException.h"

/** The degree, the knots, the multiplicities, the poles or the weights do not define a B-spline. */
class InvalidBSplineException : public java::IllegalArgumentException {
public:
    using java::IllegalArgumentException::IllegalArgumentException;
};

#endif
