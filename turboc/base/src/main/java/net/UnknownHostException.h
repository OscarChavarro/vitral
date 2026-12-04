#ifndef __UNKNOWN_HOST_EXCEPTION__
#define __UNKNOWN_HOST_EXCEPTION__

#include "java/io/IOException.h"

/**
Emulation of `java.net.UnknownHostException`: the address of a host could not
be determined.
*/
class UnknownHostException : public IOException {
  public:
    UnknownHostException() : IOException() {}
    explicit UnknownHostException(const String &message) : IOException(message) {}
    virtual ~UnknownHostException() {}
};

#endif
