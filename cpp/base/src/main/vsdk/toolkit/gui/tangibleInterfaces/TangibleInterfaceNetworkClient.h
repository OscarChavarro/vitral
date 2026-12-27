#ifndef __TANGIBLE_INTERFACE_NETWORK_CLIENT__
#define __TANGIBLE_INTERFACE_NETWORK_CLIENT__

#include "java/util/function/Consumer.h"
#include <pthread.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent.h"
class TangibleInterfaceListener;
namespace java {
namespace net {
namespace http {
class _WebSocketConnection;
}
}
}

class TangibleInterfaceNetworkClient {
private:
    java::String serviceUrl;
    /// BORROW: listeners of the application; they must live until removed or until `disconnect`;
    /// never deleted here.
    java::ArrayList<TangibleInterfaceListener*> listeners;
    pthread_mutex_t listenersMutex;
    pthread_t connectionThread;
    bool threadStarted;
    bool stopRequested;
    /// OWN: deleted in `TangibleInterfaceNetworkClient::disconnect`.
    java::net::http::_WebSocketConnection* webSocket;
    java::Consumer<bool> connectionListener;

    /// BORROW: `argRef`: valid during the call; never deleted here.
    /// BORROW (return): always null.
    static void* threadEntry(void* argRef);
    void connectAndListen();
    void notifyListeners(const TangibleInterfaceEvent& event);
    /**
    Notifies an event by marker group of the message.
    @return false if a group has an invalid number, which ends the stream
    */
    bool processMessage(const java::String& message);
    /**
    @return 1 if the group is a pose, 0 if it is not, and -1 if it has an
    invalid number
    */
    /// BORROW: `outEventRef`: valid during the call; never deleted here.
    int parseEvent(const java::String& groupJson, TangibleInterfaceEvent* outEventRef);
    /// BORROW: `keyRef`, `outRef`: valid during the call; never deleted here.
    static bool extractString(const java::String& text, const char* keyRef, java::String* outRef);
    /**
    @return 1 if the list of the key has `count` numbers, 0 if it is
    missing or has another count, and -1 if it has an invalid number
    */
    /// BORROW: `keyRef`, `valuesRef`: valid during the call; never deleted here.
    static int extractNumbers(const java::String& text, const char* keyRef, double* valuesRef, int count);

public:
    explicit TangibleInterfaceNetworkClient(const java::String& serviceUrl);
    ~TangibleInterfaceNetworkClient();

    /// BORROW: `listenerRef`: listener of the application, kept in `listeners`; must live until
    /// removed or until `disconnect`.
    void addListener(TangibleInterfaceListener* listenerRef);
    /// BORROW: `listenerRef`: valid during the call; never deleted here.
    void removeListener(TangibleInterfaceListener* listenerRef);
    void run();

    /**
    Starts the client and reports whether the websocket handshake succeeds,
    as `run(Consumer<Boolean>)` does in the Java port. The listener, if
    given, runs in the connection thread.
    @param connectionListener receives true once the client is ready to
    receive websocket messages, or false on failure
    */
    void run(const java::Consumer<bool>& connectionListener);
    void disconnect();
};

#endif
