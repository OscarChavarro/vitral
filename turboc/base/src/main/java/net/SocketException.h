#ifndef __SOCKET_EXCEPTION__
#define __SOCKET_EXCEPTION__

#include "java/io/IOException.h"

/**
Emulation of `java.net.SocketException`: an error creating or using a socket,
for example one that is closed.
*/
class SocketException : public IOException {
  public:
    SocketException() : IOException() {}
    explicit SocketException(const String &message) : IOException(message) {}
    virtual ~SocketException() {}
};

#endif
