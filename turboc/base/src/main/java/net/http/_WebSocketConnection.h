#ifndef __WEB_SOCKET_CONNECTION__
#define __WEB_SOCKET_CONNECTION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/net/Socket.h"

/**
Client side of a WebSocket connection (RFC 6455) over a `java.net.Socket`:
connects to a `ws://` URL, and reads and writes the messages (internal to
`WebSocket`, as the package-private `jdk.internal.net.http.websocket.Transport`
of the JDK).
*/
class _WebSocketConnection {
private:
    struct ParsedUrl {
        String host;
        int port;
        String path;
    };

    /// OWN: deleted in `_WebSocketConnection::~_WebSocketConnection`.
    Socket* socket;
    BOOLEAN open;
    int closeStatusCode;
    String closeReason;

    /// OWN: `socket`: ownership passes to this connection; deleted in the destructor.
    explicit _WebSocketConnection(Socket* socket);
    _WebSocketConnection(const _WebSocketConnection&);
    _WebSocketConnection& operator=(const _WebSocketConnection&);

    /// BORROW: `outUrlRef`: valid during the call; never deleted here.
    static BOOLEAN parseUrl(const String& url, ParsedUrl* outUrlRef);
    /// BORROW: `prefixRef`: valid during the call; never deleted here.
    static BOOLEAN extractStringPrefix(const String& text, const char* prefixRef);
    /// BORROW: `socketRef`, `outHeaderRef`: valid during the call; never deleted here.
    static BOOLEAN readHttpHeader(Socket* socketRef, String* outHeaderRef);
    /// BORROW: `socketRef`: valid during the call; never deleted here.
    static BOOLEAN sendHandshake(Socket* socketRef, const ParsedUrl& url);
    /// BORROW: `socketRef`, `bufferRef`: valid during the call; never deleted here.
    static BOOLEAN readExact(Socket* socketRef, unsigned char* bufferRef, int length);
    /// BORROW: `socketRef`: valid during the call; never deleted here.
    static BOOLEAN discard(Socket* socketRef, unsigned long long length);

public:
    ~_WebSocketConnection();

    /// OWN (return): new object; the caller deletes it.
    static _WebSocketConnection* connect(const String& serviceUrl);
    /**
    Reads a text message, that may come in fragments.
    @return FALSE when the server closes the connection or it fails
    */
    /// BORROW: `outPayloadRef`: valid during the call; never deleted here.
    BOOLEAN readText(String* outPayloadRef);
    /**
    Sends a close frame, as Java's `WebSocket.sendClose`: the server ends the
    connection. `close` ends it from this side.
    @return FALSE if the frame can not be sent
    */
    BOOLEAN sendClose(int statusCode, const String& reason);
    /**
    Sends a message in one frame.
    @return false if it can not be sent
    */
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    BOOLEAN sendMessage(BOOLEAN isText, const unsigned char* bytesRef, int length);
    /**
    @return the code that the server gave to end the connection, 1005 when it
    gave none, or 1006 when the connection was lost (RFC 6455)
    */
    int getCloseStatusCode() const;
    const String& getCloseReason() const;
    void close();
    BOOLEAN isOpen() const;
};

#endif
