#ifndef __WEB_SOCKET_SERVER__
#define __WEB_SOCKET_SERVER__

#include "java/lang/Runnable.h"
#include "java/lang/String.h"
#include "java/lang/Thread.h"
#include "java/net/ServerSocket.h"
#include "java/net/Socket.h"
#include "java/util/ArrayList.h"
#include "java/util/concurrent/atomic/AtomicBoolean.h"
#include "vsdk/toolkit/io/network/webSocket/WebSocketAccessPolicy.h"

class WebSocketMessageHandler;
class WebSocketServerConnection;

/**
A server of WebSocket (RFC 6455) without encryption (`ws`), with a thread for
each client: it gives each message to a handler and sends its answer back.

The policy tells who can connect. On an address that is not the loopback one, any
computer of the network can try: such a server needs a key.

The methods of this class are for the thread that made it, and not for the
handler.
*/
class WebSocketServer : public java::Runnable {
public:
    static const int MAXIMUM_CONNECTIONS = 32;

private:
    /// BORROW: handler of the caller; must outlive this object; never deleted here.
    WebSocketMessageHandler &handler;
    WebSocketAccessPolicy policy;
    /// OWN: made in `start`, deleted in `stop`.
    java::net::ServerSocket *listener;
    /// OWN: made in `start`, deleted in `stop`.
    java::Thread *thread;
    /// OWN: the elements are deleted in `stop` and, when they end, in `deleteFinished`. Only the
    /// thread of the server uses it while it runs.
    java::ArrayList<WebSocketServerConnection *> connections;
    java::AtomicBoolean stopping;

    WebSocketServer(const WebSocketServer &);
    WebSocketServer &operator=(const WebSocketServer &);

    void deleteFinished();

public:
    /**
    @param handler must outlive this server
    */
    WebSocketServer(WebSocketMessageHandler &handler, const WebSocketAccessPolicy &policy);

    /// Stops the server
    ~WebSocketServer() override;

    /**
    Starts to listen, in other threads.
    @param address address of this computer: `127.0.0.1` for its own programs,
    `0.0.0.0` for the network
    @param port the port, or 0 for a free one chosen by the system
    @return false if they can not be used, or the server was started
    */
    bool start(const java::String &address, int port);

    /// @return the port, or -1 if the server is stopped
    int getPort() const;
    bool isRunning() const { return listener != nullptr; }

    /**
    Ends the connections and waits for their threads, also for the messages that
    are being handled
    */
    void stop();

    /// The task of the thread that accepts the clients
    void run() override;
};

#endif
