#ifndef __SOCKET_INPUT_STREAM__
#define __SOCKET_INPUT_STREAM__

#include "java/io/InputStream.h"

/**
The input stream of a `Socket` (internal to `Socket`, as the package-private
`java.net.SocketInputStream` of the JDK).
*/
class _SocketInputStream : public InputStream {
    int fd_;
public:
    explicit _SocketInputStream(int fd) : fd_(fd) {}
    int read();
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int read(unsigned char* bufferRef, int offset, int length);
    void close();
};

#endif
