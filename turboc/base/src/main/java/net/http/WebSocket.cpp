#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/IOException.h"
#include "java/net/ConnectException.h"
#include "java/net/http/WebSocket.h"
#include "java/net/http/_WebSocketConnection.h"

WebSocket::WebSocket(const String &url, Listener *listenerRef) :
    url(url), listenerRef(listenerRef), lock(), client(NULL), outputClosed(FALSE), thread(NULL)
{
#ifndef VITRAL_WITHOUT_PTHREADS
    thread = new Thread(this);
    try {
        thread->start();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        // The destructor does not run
        delete thread;
        throw;
    }
#endif
#else
    run();
#endif
}

WebSocket::~WebSocket() {
    lock.lock();
    outputClosed = TRUE;
    if ( client != NULL ) {
        // The thread, that waits for a message, finds the end
        client->close();
    }
    lock.unlock();
    if ( thread != NULL ) {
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
    const BOOLEAN isAbandoned = outputClosed;
    if ( connected == NULL ) {
        outputClosed = TRUE;
    }
    else if ( isAbandoned ) {
        connected->close();
    }
    lock.unlock();
    if ( isAbandoned || listenerRef == NULL ) {
        return;
    }
    if ( connected == NULL ) {
        listenerRef->onError(*this, ConnectException(String("Can not connect to ") + url));
        return;
    }

    try {
        listenerRef->onOpen(*this);
        String message;
        while ( connected->readText(&message) ) {
            listenerRef->onText(*this, message);
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const Throwable &problem ) {
        // Thrown by the listener: as in Java, it ends the connection
        lock.lock();
        outputClosed = TRUE;
        connected->close();
        lock.unlock();
        listenerRef->onError(*this, problem);
        return;
    }
#endif
    lock.lock();
    outputClosed = TRUE;
    lock.unlock();
    listenerRef->onClose(*this, connected->getCloseStatusCode(), connected->getCloseReason());
}

void
WebSocket::sendMessage(BOOLEAN isText, const unsigned char *bytesRef, int length) {
    lock.lock();
    const BOOLEAN isSent = !outputClosed && client != NULL && client->sendMessage(isText, bytesRef, length);
    lock.unlock();
    if ( !isSent ) {
        throw IOException("Output closed");
    }
}

void
WebSocket::sendText(const String &text) {
    sendMessage(TRUE, ((const unsigned char *)(text.c_str())), text.length());
}

void
WebSocket::sendBinary(const unsigned char *bytesRef, int length) {
    sendMessage(FALSE, bytesRef, length);
}

void
WebSocket::sendClose(int statusCode, const String &reason) {
    lock.lock();
    const BOOLEAN isSent = !outputClosed && client != NULL && client->sendClose(statusCode, reason);
    outputClosed = outputClosed || isSent;
    lock.unlock();
    if ( !isSent ) {
        throw IOException("Output closed");
    }
}

BOOLEAN
WebSocket::isOutputClosed() const {
    // Locking changes the lock
    ReentrantLock &mutableLock = ((WebSocket *)(this))->lock;
    mutableLock.lock();
    const BOOLEAN isClosed = outputClosed;
    mutableLock.unlock();
    return isClosed;
}
