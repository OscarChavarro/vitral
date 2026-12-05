#ifndef __WEB_SOCKET_CLIENT__
#define __WEB_SOCKET_CLIENT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/net/Socket.h"

/**
Client side of a WebSocket connection (RFC 6455) over a `Socket`: connects to
a `ws://` URL and reads the text messages.
*/
class WebSocketClient {
private:
    struct ParsedUrl {
        String host;
        int port;
        String path;
    };

    Socket* socket;
    BOOLEAN open;

    explicit WebSocketClient(Socket* socket);
    WebSocketClient(const WebSocketClient&);
    WebSocketClient& operator=(const WebSocketClient&);

    static BOOLEAN parseUrl(const String& url, ParsedUrl* outUrl);
    static BOOLEAN extractStringPrefix(const String& text, const char* prefix);
    static BOOLEAN readHttpHeader(Socket* socket, String* outHeader);
    static BOOLEAN sendHandshake(Socket* socket, const ParsedUrl& url);
    static BOOLEAN readExact(Socket* socket, unsigned char* buffer, int length);
    static BOOLEAN discard(Socket* socket, unsigned long long length);

public:
    ~WebSocketClient();

    static WebSocketClient* connect(const String& serviceUrl);
    /**
    Reads a text message, that may come in fragments.
    @return FALSE when the server closes the connection or it fails
    */
    BOOLEAN readText(String* outPayload);
    /**
    Sends a close frame, as Java's `WebSocket.sendClose`: the server ends the
    connection. `close` ends it from this side.
    @return FALSE if the frame can not be sent
    */
    BOOLEAN sendClose(int statusCode, const String& reason);
    void close();
    BOOLEAN isOpen() const;
};

#endif
