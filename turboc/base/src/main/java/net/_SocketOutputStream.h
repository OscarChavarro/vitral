#ifndef __SOCKET_OUTPUT_STREAM__
#define __SOCKET_OUTPUT_STREAM__

#include "java/io/OutputStream.h"

/**
The output stream of a `Socket` (internal to `Socket`, as the package-private
`java.net.SocketOutputStream` of the JDK).
*/
class _SocketOutputStream : public OutputStream {
    int fd_;
public:
    explicit _SocketOutputStream(int fd) : fd_(fd) {}
    void write(int value);
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void write(const unsigned char* bufferRef, int offset, int length);
    void flush() {}
    void close();
};

#endif
