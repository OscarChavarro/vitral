#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceListener.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceNetworkClient.h"
#include "vsdk/toolkit/io/network/WebSocketClient.h"

/// BORROW: `needleRef`: valid during the call; never deleted here.
static int findText(const String& text, const char* needleRef, int fromIndex = 0)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* baseRef = text.c_str();
    /// BORROW: result of `strstr`; valid in this function; never deleted here.
    const char* pRef = strstr(baseRef + fromIndex, needleRef);
    if ( pRef == 0 ) {
        return -1;
    }
    return ((int)(pRef - baseRef));
}

/// Java's `\s` white space
static BOOLEAN isJavaSpace(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\x0B' || c == '\f' || c == '\r';
}

/**
@return the index after the white space from `p` on
*/
static int skipSpaces(const String& text, int p)
{
    while ( p < text.length() && isJavaSpace(text.charAt(p)) ) {
        p++;
    }
    return p;
}

/**
Finds, as Java's `Matcher.find`, the pattern `"key"\s*:\s*<open>([^<close>]*)<close>`
in the text.
@return TRUE and the group of the first match, or FALSE if there is none
*/
/// BORROW: `keyRef`, `outRef`: valid during the call; never deleted here.
static BOOLEAN findField(const String& text, const char* keyRef, char open, char close, String* outRef)
{
    String needle = String("\"") + keyRef + "\"";
    int from = 0;
    int p;
    while ( (p = findText(text, needle.c_str(), from)) != -1 ) {
        from = p + 1;
        int q = skipSpaces(text, p + needle.length());
        if ( q >= text.length() || text.charAt(q) != ':' ) {
            continue;
        }
        q = skipSpaces(text, q + 1);
        if ( q >= text.length() || text.charAt(q) != open ) {
            continue;
        }
        int end = text.indexOf(close, q + 1);
        if ( end == -1 ) {
            continue;
        }
        *outRef = text.substring(q + 1, end);
        return TRUE;
    }
    return FALSE;
}

/**
Java's `Double.parseDouble`, without its exception: leading and trailing
white space is ignored, and a float or double suffix accepted.
@return FALSE if the text is not a number
*/
/// BORROW: `outValueRef`: valid during the call; never deleted here.
static BOOLEAN parseNumber(const String& text, double* outValueRef)
{
    String trimmed = text.trim();
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* startRef = trimmed.c_str();
    if ( *startRef == '\0' ) {
        return FALSE;
    }
    /// BORROW: points into the parsed text; valid during this call.
    char* endRef = NULL;
    *outValueRef = strtod(startRef, &endRef);
    if ( endRef == startRef ) {
        return FALSE;
    }
    if ( *endRef == 'd' || *endRef == 'D' || *endRef == 'f' || *endRef == 'F' ) {
        endRef++;
    }
    return *endRef == '\0';
}

TangibleInterfaceNetworkClient::TangibleInterfaceNetworkClient(const String& serviceUrl)
    : serviceUrl(serviceUrl),
      threadStarted(FALSE),
      stopRequested(FALSE),
      webSocket(0),
      connectionListenerRef(NULL)
{
    pthread_mutex_init(&listenersMutex, 0);
}

TangibleInterfaceNetworkClient::~TangibleInterfaceNetworkClient()
{
    disconnect();
    pthread_mutex_destroy(&listenersMutex);
}

void TangibleInterfaceNetworkClient::addListener(TangibleInterfaceListener* listenerRef)
{
    if ( listenerRef == 0 ) {
        return;
    }

    pthread_mutex_lock(&listenersMutex);
    listeners.add(listenerRef);
    pthread_mutex_unlock(&listenersMutex);
}

void TangibleInterfaceNetworkClient::removeListener(TangibleInterfaceListener* listenerRef)
{
    pthread_mutex_lock(&listenersMutex);
    listeners.remove(listenerRef);
    pthread_mutex_unlock(&listenersMutex);
}

void TangibleInterfaceNetworkClient::run()
{
    run(NULL);
}

void TangibleInterfaceNetworkClient::run(
    Consumer<BOOLEAN>* connectionListenerRef)
{
    if ( threadStarted ) {
        return;
    }
    this->connectionListenerRef = connectionListenerRef;
    threadStarted = pthread_create(&connectionThread, 0, threadEntry, this) == 0;
}

void TangibleInterfaceNetworkClient::disconnect()
{
    stopRequested = TRUE;
    if ( webSocket != 0 ) {
        webSocket->sendClose(1000, "Client disconnect");
        webSocket->close();
    }
    if ( threadStarted && !pthread_equal(pthread_self(), connectionThread) ) {
        pthread_join(connectionThread, 0);
        threadStarted = FALSE;
    }
    delete webSocket;
    webSocket = 0;
}

void* TangibleInterfaceNetworkClient::threadEntry(void* argRef)
{
    /// BORROW: parameter `argRef`; valid in this function; never deleted here.
    TangibleInterfaceNetworkClient* clientRef = ((TangibleInterfaceNetworkClient*)(argRef));
    if ( clientRef != 0 ) {
        clientRef->connectAndListen();
    }
    return 0;
}

void TangibleInterfaceNetworkClient::connectAndListen()
{
    webSocket = WebSocketClient::connect(serviceUrl);
    if ( webSocket == 0 ) {
        printf("Tangible interface server not found at %s\n", serviceUrl.c_str());
        if ( connectionListenerRef != NULL ) {
            connectionListenerRef->accept(FALSE);
        }
        return;
    }
    if ( stopRequested ) {
        webSocket->close();
        return;
    }
    if ( connectionListenerRef != NULL ) {
        connectionListenerRef->accept(TRUE);
    }

    while ( !stopRequested ) {
        String payload;
        if ( !webSocket->readText(&payload) ) {
            break;
        }
        if ( !processMessage(payload) ) {
            printf("Tangible interface connection error on %s: invalid number\n",
                        serviceUrl.c_str());
            break;
        }
    }
    if ( webSocket != 0 ) {
        webSocket->close();
    }
}

void TangibleInterfaceNetworkClient::notifyListeners(const TangibleInterfaceEvent& event)
{
    ArrayList<TangibleInterfaceListener*> snapshot;

    pthread_mutex_lock(&listenersMutex);
    long i;
    for ( i = 0; i < listeners.size(); i++ ) {
        snapshot.add(listeners.get(i));
    }
    pthread_mutex_unlock(&listenersMutex);

    for ( i = 0; i < snapshot.size(); i++ ) {
        /// BORROW: element of `snapshot`; valid in this function; never deleted here.
        TangibleInterfaceListener* listenerRef = snapshot.get(i);
        if ( listenerRef != 0 ) {
            listenerRef->tangibleInterfaceEventReceived(event);
        }
    }
}

BOOLEAN TangibleInterfaceNetworkClient::processMessage(const String& message)
{
    // The groups of the pattern `\{[^{}]*\}`, found as Java's `Matcher.find`
    int len = message.length();
    int i = 0;
    while ( i < len ) {
        if ( message.charAt(i) != '{' ) {
            i++;
            continue;
        }
        int j = i + 1;
        while ( j < len && message.charAt(j) != '{' && message.charAt(j) != '}' ) {
            j++;
        }
        if ( j >= len || message.charAt(j) == '{' ) {
            i++;
            continue;
        }
        TangibleInterfaceEvent event;
        int parsed = parseEvent(message.substring(i, j + 1), &event);
        if ( parsed < 0 ) {
            return FALSE;
        }
        if ( parsed > 0 ) {
            notifyListeners(event);
        }
        i = j + 1;
    }
    return TRUE;
}

int TangibleInterfaceNetworkClient::parseEvent(const String& groupJson, TangibleInterfaceEvent* outEventRef)
{
    String id;
    double positionValues[3];
    double quaternionValues[4];

    BOOLEAN hasId = extractString(groupJson, "label", &id);
    int position = extractNumbers(groupJson, "position", positionValues, 3);
    if ( position < 0 ) {
        return -1;
    }
    int quaternion = extractNumbers(groupJson, "quaternion", quaternionValues, 4);
    if ( quaternion < 0 ) {
        return -1;
    }
    if ( !hasId || position == 0 || quaternion == 0 ) {
        return 0;
    }

    Vector3Dd positionVector(positionValues[0], positionValues[1], positionValues[2]);
    Vector3Dd direction(quaternionValues[1], quaternionValues[2], quaternionValues[3]);
    Quaterniond rotation(direction, quaternionValues[0]);
    *outEventRef = TangibleInterfaceEvent(id, positionVector, rotation);
    return 1;
}

BOOLEAN TangibleInterfaceNetworkClient::extractString(const String& text, const char* keyRef, String* outRef)
{
    return findField(text, keyRef, '"', '"', outRef);
}

int TangibleInterfaceNetworkClient::extractNumbers(const String& text, const char* keyRef, double* valuesRef, int count)
{
    String list;
    if ( !findField(text, keyRef, '[', ']', &list) ) {
        return 0;
    }

    // Java's `split(",")`: the empty tokens at the end are left out, but a
    // list without commas is one token, even if it is empty
    int last = list.length();
    while ( last > 0 && list.charAt(last - 1) == ',' ) {
        last--;
    }
    int tokens = (list.length() == 0) ? 1 : 0;
    int i;
    if ( last > 0 ) {
        tokens = 1;
        for ( i = 0; i < last; i++ ) {
            if ( list.charAt(i) == ',' ) {
                tokens++;
            }
        }
    }
    if ( tokens != count ) {
        return 0;
    }

    int start = 0;
    for ( i = 0; i < count; i++ ) {
        int end = list.indexOf(',', start);
        if ( end == -1 || end > last ) {
            end = last;
        }
        if ( !parseNumber(list.substring(start, end), &valuesRef[i]) ) {
            // Java ends the stream with a NumberFormatException
            return -1;
        }
        start = end + 1;
    }
    return 1;
}
