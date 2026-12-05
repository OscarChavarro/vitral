#ifndef __TNGBL_INTRFC_NTWRK_CLNT__
#define __TNGBL_INTRFC_NTWRK_CLNT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/PosixThreads.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/function/Consumer.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent.h"
class TangibleInterfaceListener;
class WebSocketClient;

class TangibleInterfaceNetworkClient {
private:
    String serviceUrl;
    ArrayList<TangibleInterfaceListener*> listeners;
    pthread_mutex_t listenersMutex;
    pthread_t connectionThread;
    BOOLEAN threadStarted;
    BOOLEAN stopRequested;
    WebSocketClient* webSocket;
    Consumer<BOOLEAN>* connectionListener;

    static void* threadEntry(void* arg);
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
    int parseEvent(const String& groupJson, TangibleInterfaceEvent* outEvent);
    static BOOLEAN extractString(const String& text, const char* key, String* out);
    /**
    @return 1 if the list of the key has `count` numbers, 0 if it is
    missing or has another count, and -1 if it has an invalid number
    */
    static int extractNumbers(const String& text, const char* key, double* values, int count);

public:
    explicit TangibleInterfaceNetworkClient(const String& serviceUrl);
    ~TangibleInterfaceNetworkClient();

    void addListener(TangibleInterfaceListener* listener);
    void removeListener(TangibleInterfaceListener* listener);
    void run();

    /**
    Starts the client and reports whether the websocket handshake succeeds,
    as `run(Consumer<Boolean>)` does in the Java port. The listener, if
    given, runs in the connection thread.
    @param connectionListener receives true once the client is ready to
    receive websocket messages, or false on failure (not owned, may be null)
    */
    void run(Consumer<BOOLEAN>* connectionListener);
    void disconnect();
};

#endif
