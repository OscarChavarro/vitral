#ifndef __EXCEPTION_TEST_PROGRAM__
#define __EXCEPTION_TEST_PROGRAM__

#include "kernel/ArgList.h"

// The kernel side of exceptiontest (ExceptionTest.cpp): the built-in program entry, registered in .programs by
// ExceptionTestProgram.cpp itself, so that ProgramsMainFunctionsIndex.cpp does not depend on BUILD_TESTS.
class ExceptionTestProgram {
public:
    static int main(const ArgList &args);
};

#endif
