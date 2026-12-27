#include "java/io/IOException.h"
#include "java/net/ConnectException.h"
#include "java/net/http/WebSocket.h"
#include "java/net/http/_WebSocketConnection.h"

namespace java {
namespace net {
namespace http {

WebSocket::WebSocket(const java::String &url, Listener *listenerRef) :
    url(url), listenerRef(listenerRef), lock(), client(nullptr), outputClosed(false), thread(nullptr)
{
#ifdef VITRAL_WITH_POSIX_THREADS
    thread = new java::Thread(this);
    try {
        thread->start();
    }
    catch ( ... ) {
        // The destructor does not run
        delete thread;
        throw;
    }
#else
    run();
#endif
}

WebSocket::~WebSocket() {
    lock.lock();
    outputClosed = true;
    if ( client != nullptr ) {
        // The thread, that waits for a message, finds the end
        client->close();
    }
    lock.unlock();
    if ( thread != nullptr ) {
        thread->join();
        delete thread;
    }
    delete client;
}

void
WebSocket::run() {
    /// OWN: handed to `client`, or null.
    _WebSocketConnection *connected = _WebSocketConnection::connect(url);
    lock.lock();
    client = connected;
    const bool isAbandoned = outputClosed;
    if ( connected == nullptr ) {
        outputClosed = true;
    }
    else if ( isAbandoned ) {
        connected->close();
    }
    lock.unlock();
    if ( isAbandoned || listenerRef == nullptr ) {
        return;
    }
    if ( connected == nullptr ) {
        listenerRef->onError(*this, ConnectException(java::String("Can not connect to ") + url));
        return;
    }

    try {
        listenerRef->onOpen(*this);
        java::String message;
        while ( connected->readText(&message) ) {
            listenerRef->onText(*this, message);
        }
    }
    catch ( const java::Throwable &problem ) {
        // Thrown by the listener: as in Java, it ends the connection
        lock.lock();
        outputClosed = true;
        connected->close();
        lock.unlock();
        listenerRef->onError(*this, problem);
        return;
    }
    lock.lock();
    outputClosed = true;
    lock.unlock();
    listenerRef->onClose(*this, connected->getCloseStatusCode(), connected->getCloseReason());
}

void
WebSocket::sendMessage(bool isText, const unsigned char *bytesRef, int length) {
    lock.lock();
    const bool isSent = !outputClosed && client != nullptr && client->sendMessage(isText, bytesRef, length);
    lock.unlock();
    if ( !isSent ) {
        throw java::IOException("Output closed");
    }
}

void
WebSocket::sendText(const java::String &text) {
    sendMessage(true, reinterpret_cast<const unsigned char *>(text.c_str()), text.length());
}

void
WebSocket::sendBinary(const unsigned char *bytesRef, int length) {
    sendMessage(false, bytesRef, length);
}

void
WebSocket::sendClose(int statusCode, const java::String &reason) {
    lock.lock();
    const bool isSent = !outputClosed && client != nullptr && client->sendClose(statusCode, reason);
    outputClosed = outputClosed || isSent;
    lock.unlock();
    if ( !isSent ) {
        throw java::IOException("Output closed");
    }
}

bool
WebSocket::isOutputClosed() const {
    // Locking changes the lock
    java::ReentrantLock &mutableLock = const_cast<WebSocket *>(this)->lock;
    mutableLock.lock();
    const bool isClosed = outputClosed;
    mutableLock.unlock();
    return isClosed;
}

}
}
}
