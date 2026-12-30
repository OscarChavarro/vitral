#ifndef __JAVA_NET_SOCKET_INPUT_STREAM__
#define __JAVA_NET_SOCKET_INPUT_STREAM__

#include "java/io/InputStream.h"
#include "java/net/_SocketDescriptor.h"
namespace java {
namespace net {

/**
The input stream of a `Socket` (internal to `Socket`, as the package-private
`java.net.SocketInputStream` of the JDK).
*/
class _SocketInputStream : public java::InputStream {
    /// BORROW: descriptor of the `Socket` that holds this stream; never deleted here.
    _SocketDescriptor* descriptorRef;
public:
    /// BORROW: `descriptorRef`: descriptor of the `Socket` that holds this stream; never deleted here.
    explicit _SocketInputStream(_SocketDescriptor* descriptorRef) : descriptorRef(descriptorRef) {}
    int read() override;
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int read(unsigned char* bufferRef, int offset, int length) override;
    // As in Java, it closes the socket too
    void close() override;
};

} // net
} // java

#endif
