#ifndef __TNGBL_INTRFC_NTWRK_CLNT__
#define __TNGBL_INTRFC_NTWRK_CLNT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/PosixThreads.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/function/Consumer.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent.h"
class TangibleInterfaceListener;
class _WebSocketConnection;

class TangibleInterfaceNetworkClient {
private:
    String serviceUrl;
    /// BORROW: listeners of the application; they must live until removed or until `disconnect`;
    /// never deleted here.
    ArrayList<TangibleInterfaceListener*> listeners;
    pthread_mutex_t listenersMutex;
    pthread_t connectionThread;
    BOOLEAN threadStarted;
    BOOLEAN stopRequested;
    /// OWN: deleted in `TangibleInterfaceNetworkClient::disconnect`.
    _WebSocketConnection* webSocket;
    /// BORROW: listener of the caller of `run`, or null; used while `run` lasts; never deleted
    /// here.
    Consumer<BOOLEAN>* connectionListenerRef;

    /// BORROW: `argRef`: valid during the call; never deleted here.
    /// BORROW (return): always null.
    static void* threadEntry(void* argRef);
    void connectAndListen();
    void notifyListeners(const TangibleInterfaceEvent& event);
    /**
    Notifies an event by marker group of the message.
    @return FALSE if a group has an invalid number, which ends the stream
    */
    BOOLEAN processMessage(const String& message);
    /**
    @return 1 if the group is a pose, 0 if it is not, and -1 if it has an
    invalid number
    */
    /// BORROW: `outEventRef`: valid during the call; never deleted here.
    int parseEvent(const String& groupJson, TangibleInterfaceEvent* outEventRef);
    /// BORROW: `keyRef`, `outRef`: valid during the call; never deleted here.
    static BOOLEAN extractString(const String& text, const char* keyRef, String* outRef);
    /**
    @return 1 if the list of the key has `count` numbers, 0 if it is
    missing or has another count, and -1 if it has an invalid number
    */
    /// BORROW: `keyRef`, `valuesRef`: valid during the call; never deleted here.
    static int extractNumbers(const String& text, const char* keyRef, double* valuesRef, int count);

public:
    explicit TangibleInterfaceNetworkClient(const String& serviceUrl);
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
    @param connectionListenerRef receives true once the client is ready to
    receive websocket messages, or false on failure (not owned, may be null)
    */
    /// BORROW: `connectionListenerRef`: kept in attribute `connectionListenerRef` (see its owner);
    /// never deleted here.
    void run(Consumer<BOOLEAN>* connectionListenerRef);
    void disconnect();
};

#endif
