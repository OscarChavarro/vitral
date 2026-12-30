#ifndef __WEB_SOCKET_SERVER_CONNECTION__
#define __WEB_SOCKET_SERVER_CONNECTION__

#include "java/lang/Runnable.h"
#include "java/lang/String.h"
#include "java/lang/Thread.h"
#include "java/net/Socket.h"
#include "java/util/ArrayList.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

class WebSocketAccessPolicy;
class WebSocketMessageHandler;

/**
A client connected to a `WebSocketServer` (RFC 6455), with the thread that
answers its messages, one after the other. It takes messages of text, whole or
in fragments, answers the pings, and ends the connection of a client that does
not follow the protocol.
*/
class WebSocketServerConnection : public java::Runnable {
public:
    static const int MAXIMUM_MESSAGE_SIZE = 1024 * 1024;

private:
    static const int CONTINUATION = 0;
    static const int TEXT = 1;
    static const int CLOSE = 8;
    static const int PING = 9;
    static const int PONG = 10;
    static const int NORMAL_CLOSURE = 1000;
    static const int PROTOCOL_ERROR = 1002;
    static const int UNSUPPORTED_DATA = 1003;
    static const int MESSAGE_TOO_BIG = 1009;
    static const int MAXIMUM_CONTROL_SIZE = 125;
    static const int MAXIMUM_HEADER_SIZE = 8192;
    static const int HANDSHAKE_TIMEOUT = 10000;

    /// BORROW: handler of the server; must outlive this connection; never deleted here.
    WebSocketMessageHandler &handler;
    /// BORROW: policy of the server; must outlive this connection; never deleted here.
    const WebSocketAccessPolicy &policy;
    /// OWN: deleted in the destructor.
    java::net::Socket *socket;
    java::Thread thread;
    // Protects `finished`, and the socket from an interruption while it closes
    java::ReentrantLock lock;
    bool finished;

    WebSocketServerConnection(const WebSocketServerConnection &);
    WebSocketServerConnection &operator=(const WebSocketServerConnection &);

    static java::String headerValueOf(const java::String &header, const java::String &name);
    bool readHeader(java::String &header);
    bool shakeHands();
    void serve();
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    bool readExactly(unsigned char *bytesRef, int length);
    /**
    @return the code to end the connection with, or 0 to go on
    */
    int readFrame(java::ArrayList<unsigned char> &message, bool &isInMessage);
    int readPayload(bool isControl, int size, java::ArrayList<unsigned char> &payload);
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    void sendFrame(int opcode, const unsigned char *bytesRef, int length);
    void sendClose(int statusCode);
    void write(const java::String &text);

public:
    /**
    @param secWebSocketKey the key that a client gives in its request
    @return the one that proves that the server understood it
    */
    static java::String acceptKeyOf(const java::String &secWebSocketKey);

    /**
    @param handler, policy must outlive this connection
    */
    /// OWN: `socket`: ownership passes to this connection; deleted in the destructor.
    WebSocketServerConnection(WebSocketMessageHandler &handler, const WebSocketAccessPolicy &policy,
        java::net::Socket *socket);

    /// Waits for the end of the thread
    ~WebSocketServerConnection() override;

    void start();
    void run() override;

    /// @return true when the thread does not use the socket any more
    bool isFinished();

    /**
    Ends the connection from another thread
    */
    void interrupt();
};

#endif
