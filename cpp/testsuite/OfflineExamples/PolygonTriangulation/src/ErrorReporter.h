#ifndef __ERROR_REPORTER__
#define __ERROR_REPORTER__

#include "java/lang/String.h"

class ErrorReporter {
  public:
    /// Logs the message and throws it in a VSDKFatalException.
    static void fail(const char* method, const java::String& message);
};

#endif
