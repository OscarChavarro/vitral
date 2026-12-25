#ifndef __FATAL_ERRORS_AS_EXCEPTIONS__
#define __FATAL_ERRORS_AS_EXCEPTIONS__

#include "vsdk/toolkit/common/logging/Logger.h"

/**
While it lives, a fatal error reported to the `Logger` is a
`VSDKFatalException` and not the end of the process, as always in Java.
*/
class FatalErrorsAsExceptions {
  private:
    bool previous;

  public:
    FatalErrorsAsExceptions() : previous(Logger::isWithSystemExit()) { Logger::setWithSystemExit(false); }
    ~FatalErrorsAsExceptions() { Logger::setWithSystemExit(previous); }
};

#endif
