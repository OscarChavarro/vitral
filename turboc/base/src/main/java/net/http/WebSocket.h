#ifndef __WEB_SOCKET__
#define __WEB_SOCKET__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Runnable.h"
#include "java/lang/String.h"
#include "java/lang/Thread.h"
#include "java/lang/Throwable.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

class _WebSocketConnection;

/**
Emulation of `java.net.http.WebSocket`: a connection with a server that sends and
takes messages (RFC 6455).

C++ port note: as in the TypeScript port, the constructor starts to connect and
the listener is told when it is done; a thread of this object does it, and calls
the listener for each message. Without POSIX threads, the constructor does it all
and returns when the connection ends. Only the `ws` addresses can be used.
*/
class WebSocket : private Runnable {
  public:
    enum { NORMAL_CLOSURE = 1000 };

    /**
    Emulation of `java.net.http.WebSocket.Listener`: what happens in the
    connection. The methods do nothing by default. They are called from the
    thread of the socket, which they must not delete.
    */
    class Listener {
      public:
        virtual ~Listener() {}
        virtual void onOpen(WebSocket &) {}
        virtual void onText(WebSocket &, const String &) {}

        /**
        The connection ended.
        @param statusCode code given by the server: 1005 when it gave none,
        and 1006 when the connection was lost
        */
        virtual void onClose(WebSocket &, int /*statusCode*/, const String & /*reason*/) {}

        /**
        The connection was not possible, or `onOpen` or `onText` threw an
        exception, which ends it. No other method is called after this one.
        */
        virtual void onError(WebSocket &, const Throwable &) {}
    };

  private:
    String url;
    /// BORROW: listener of the caller, or null; must outlive this object; never deleted here.
    Listener *listenerRef;
    ReentrantLock lock;
    /// OWN: null until there is a connection; deleted in the destructor.
    _WebSocketConnection *client;
    BOOLEAN outputClosed;
    /// OWN: joined and deleted in the destructor.
    Thread *thread;

    WebSocket(const WebSocket &other);
    WebSocket &operator=(const WebSocket &other);

    virtual void
    run();

    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    void
    sendMessage(BOOLEAN isText, const unsigned char *bytesRef, int length);

  public:
    /**
    @param url address `ws://host[:port][/path]`
    */
    /// BORROW: `listenerRef`: listener of the caller, or null; must outlive this object; never
    /// deleted here.
    explicit WebSocket(const String &url, Listener *listenerRef = NULL);

    /**
    Ends the connection and waits for the thread of this object.
    */
    ~WebSocket();

    /**
    @throws IOException when there is no connection, or it was closed
    */
    void
    sendText(const String &text);

    /**
    @throws IOException as `sendText`
    */
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    void
    sendBinary(const unsigned char *bytesRef, int length);

    /**
    Tells the server that this side will not send more messages.
    @throws IOException as `sendText`
    */
    void
    sendClose(int statusCode = NORMAL_CLOSURE, const String &reason = String());

    BOOLEAN
    isOutputClosed() const;
};

#endif
