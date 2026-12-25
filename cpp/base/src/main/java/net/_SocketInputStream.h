#ifndef __JAVA_NET_SOCKET_INPUT_STREAM__
#define __JAVA_NET_SOCKET_INPUT_STREAM__

#include "java/io/InputStream.h"
namespace java {
namespace net {

/**
The input stream of a `Socket` (internal to `Socket`, as the package-private
`java.net.SocketInputStream` of the JDK).
*/
class _SocketInputStream : public java::InputStream {
    int fd_;
public:
    explicit _SocketInputStream(int fd) : fd_(fd) {}
    int read() override;
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int read(unsigned char* bufferRef, int offset, int length) override;
    void close() override;
};

} // net
} // java

#endif
