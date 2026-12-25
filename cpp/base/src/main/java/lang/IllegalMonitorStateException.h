#ifndef __JAVA_ILLEGAL_MONITOR_STATE_EXCEPTION__
#define __JAVA_ILLEGAL_MONITOR_STATE_EXCEPTION__

#include "java/lang/RuntimeException.h"

namespace java {

/**
Emulation of `java.lang.IllegalMonitorStateException`.
*/
class IllegalMonitorStateException : public RuntimeException {
  public:
    IllegalMonitorStateException() : RuntimeException() {}
    explicit IllegalMonitorStateException(const String &message) : RuntimeException(message) {}
    virtual ~IllegalMonitorStateException() {}
};

}

#endif
