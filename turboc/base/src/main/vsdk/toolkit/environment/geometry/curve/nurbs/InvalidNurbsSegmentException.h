#ifndef __INVALID_NURBS_SEGMENT_EXCEP__
#define __INVALID_NURBS_SEGMENT_EXCEP__

#include "java/lang/IllegalArgumentException.h"

/** The part of a curve or a surface between two parameters does not exist: it is empty, or longer than the period. */
class InvalidNurbsSegmentException : public IllegalArgumentException {
public:
    InvalidNurbsSegmentException() : IllegalArgumentException() {}
    InvalidNurbsSegmentException(const String& message) : IllegalArgumentException(message) {}
    virtual ~InvalidNurbsSegmentException() {}
};

#endif
