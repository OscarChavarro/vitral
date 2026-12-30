#include "java/net/InetAddress.h"
#include "java/net/SocketTimeoutException.h"
#include "java/net/UnknownHostException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/network/webSocket/WebSocketServer.h"
#include "vsdk/toolkit/io/network/webSocket/WebSocketServerConnection.h"

const int WebSocketServer::MAXIMUM_CONNECTIONS;

namespace {

const int BACKLOG = 16;

// How often the thread of the server looks if it has to stop
const int ACCEPT_TIMEOUT = 200;

}

WebSocketServer::WebSocketServer(WebSocketMessageHandler &handler, const WebSocketAccessPolicy &policy)
    : handler(handler), policy(policy), listener(nullptr), thread(nullptr), stopping(false)
{
}

WebSocketServer::~WebSocketServer()
{
    stop();
}

bool
WebSocketServer::start(const java::String &address, int port)
{
    if ( isRunning() ) {
        return false;
    }
    try {
        listener = new java::net::ServerSocket(port, BACKLOG, java::net::InetAddress::getByName(address));
    }
    catch ( const java::net::UnknownHostException & ) {
        return false;
    }
    if ( !listener->isBound() ) {
        delete listener;
        listener = nullptr;
        return false;
    }
    listener->setSoTimeout(ACCEPT_TIMEOUT);
    stopping.set(false);
    thread = new java::Thread(this);
    thread->start();
    return true;
}

int
WebSocketServer::getPort() const
{
    return listener == nullptr ? -1 : listener->getLocalPort();
}

void
WebSocketServer::stop()
{
    if ( !isRunning() ) {
        return;
    }
    stopping.set(true);
    thread->join();
    delete thread;
    thread = nullptr;
    delete listener;
    listener = nullptr;
    for ( long i = 0; i < connections.size(); i++ ) {
        connections.get(i)->interrupt();
    }
    for ( long i = 0; i < connections.size(); i++ ) {
        delete connections.get(i);
    }
    connections.clear();
}

void
WebSocketServer::run()
{
    while ( !stopping.get() ) {
        /// OWN: ownership passes to a connection, or it is deleted when there are too many.
        java::net::Socket *socket = nullptr;
        try {
            socket = listener->accept();
            if ( socket == nullptr ) {
                // For example, there are no more descriptors: it may pass
                java::Thread::sleep(ACCEPT_TIMEOUT);
            }
        }
        catch ( const java::net::SocketTimeoutException & ) {
            socket = nullptr;
        }
        deleteFinished();
        if ( socket != nullptr && connections.size() < MAXIMUM_CONNECTIONS ) {
            /// OWN: kept in `connections`.
            WebSocketServerConnection *connection = new WebSocketServerConnection(handler, policy, socket);
            connections.add(connection);
            connection->start();
        }
        else {
            delete socket;
        }
    }
}

void
WebSocketServer::deleteFinished()
{
    for ( long i = connections.size() - 1; i >= 0; i-- ) {
        if ( connections.get(i)->isFinished() ) {
            delete connections.remove(i);
        }
    }
}
