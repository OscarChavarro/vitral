#ifndef __WEB_SOCKET_CLIENT__
#define __WEB_SOCKET_CLIENT__

#include "java/lang/String.h"
#include "java/net/Socket.h"

/**
Client side of a WebSocket connection (RFC 6455) over a `java::net::Socket`:
connects to a `ws://` URL and reads the text messages.
*/
class WebSocketClient {
private:
    struct ParsedUrl {
        java::String host;
        int port;
        java::String path;
    };

    /// OWN: deleted in `WebSocketClient::~WebSocketClient`.
    java::net::Socket* socket;
    bool open;
    int closeStatusCode;
    java::String closeReason;

    /// OWN: `socket`: ownership passes to this client; deleted in the destructor.
    explicit WebSocketClient(java::net::Socket* socket);
    WebSocketClient(const WebSocketClient&);
    WebSocketClient& operator=(const WebSocketClient&);

    /// BORROW: `outUrlRef`: valid during the call; never deleted here.
    static bool parseUrl(const java::String& url, ParsedUrl* outUrlRef);
    /// BORROW: `prefixRef`: valid during the call; never deleted here.
    static bool extractStringPrefix(const java::String& text, const char* prefixRef);
    /// BORROW: `socketRef`, `outHeaderRef`: valid during the call; never deleted here.
    static bool readHttpHeader(java::net::Socket* socketRef, java::String* outHeaderRef);
    /// BORROW: `socketRef`: valid during the call; never deleted here.
    static bool sendHandshake(java::net::Socket* socketRef, const ParsedUrl& url);
    /// BORROW: `socketRef`, `bufferRef`: valid during the call; never deleted here.
    static bool readExact(java::net::Socket* socketRef, unsigned char* bufferRef, int length);
    /// BORROW: `socketRef`: valid during the call; never deleted here.
    static bool discard(java::net::Socket* socketRef, unsigned long long length);

public:
    ~WebSocketClient();

    /// OWN (return): new object; the caller deletes it.
    static WebSocketClient* connect(const java::String& serviceUrl);
    /**
    Reads a text message, that may come in fragments.
    @return false when the server closes the connection or it fails
    */
    /// BORROW: `outPayloadRef`: valid during the call; never deleted here.
    bool readText(java::String* outPayloadRef);
    /**
    Sends a close frame, as Java's `WebSocket.sendClose`: the server ends the
    connection. `close` ends it from this side.
    @return false if the frame can not be sent
    */
    bool sendClose(int statusCode, const java::String& reason);
    /**
    Sends a message in one frame.
    @return false if it can not be sent
    */
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    bool sendMessage(bool isText, const unsigned char* bytesRef, int length);
    /**
    @return the code that the server gave to end the connection, 1005 when it
    gave none, or 1006 when the connection was lost (RFC 6455)
    */
    int getCloseStatusCode() const;
    const java::String& getCloseReason() const;
    void close();
    bool isOpen() const;
};

#endif
