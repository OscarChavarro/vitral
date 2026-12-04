#ifndef __BIND_EXCEPTION__
#define __BIND_EXCEPTION__

#include "java/net/SocketException.h"

/**
Emulation of `java.net.BindException`: a socket can not use the requested
local port, for example because another socket has it.
*/
class BindException : public SocketException {
  public:
    BindException() : SocketException() {}
    explicit BindException(const String &message) : SocketException(message) {}
    virtual ~BindException() {}
};

#endif
