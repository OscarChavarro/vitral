#ifndef __EXECUTION_EXCEPTION__
#define __EXECUTION_EXCEPTION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Exception.h"
#include "java/lang/String.h"

/**
Emulation of `java.util.concurrent.ExecutionException`: a task threw an
exception.

Deviation from Java: there is no cause; the message is the one that it had.
*/
class ExecutionException : public Exception {
public:
    explicit ExecutionException(const String& msg) : Exception(msg) {}
    virtual ~ExecutionException() {}
};

#endif
