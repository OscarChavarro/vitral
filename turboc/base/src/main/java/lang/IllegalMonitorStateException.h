#ifndef __ILLEGAL_MONITOR_STATE_EX__
#define __ILLEGAL_MONITOR_STATE_EX__

#include "java/lang/RuntimeException.h"

/**
Emulation of `java.lang.IllegalMonitorStateException`.
*/
class IllegalMonitorStateException : public RuntimeException {
  public:
    IllegalMonitorStateException() : RuntimeException() {}
    IllegalMonitorStateException(const String &message) :
        RuntimeException(message) {}
    virtual ~IllegalMonitorStateException() {}
};

#endif
