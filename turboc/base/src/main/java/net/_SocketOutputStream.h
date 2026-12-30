#ifndef __SOCKET_OUTPUT_STREAM__
#define __SOCKET_OUTPUT_STREAM__

#include "java/io/OutputStream.h"
#include "java/net/_SocketDescriptor.h"

/**
The output stream of a `Socket` (internal to `Socket`, as the package-private
`java.net.SocketOutputStream` of the JDK).
*/
class _SocketOutputStream : public OutputStream {
    /// BORROW: descriptor of the `Socket` that holds this stream; never deleted here.
    _SocketDescriptor* descriptorRef;
public:
    /// BORROW: `descriptorRef`: descriptor of the `Socket` that holds this stream; never deleted here.
    explicit _SocketOutputStream(_SocketDescriptor* descriptorRef);
    void write(int value);
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void write(const unsigned char* bufferRef, int offset, int length);
    void flush() {}
    // As in Java, it closes the socket too
    void close();
};

#endif
