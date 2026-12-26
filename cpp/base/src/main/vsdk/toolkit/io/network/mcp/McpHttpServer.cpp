#include "java/io/OutputStream.h"
#include "java/lang/Throwable.h"
#include "java/net/InetAddress.h"
#include "java/net/SocketTimeoutException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/network/mcp/McpHttpServer.h"

const int McpHttpServer::DEFAULT_IDLE_TIMEOUT;
const int McpHttpServer::DEFAULT_REQUEST_TIMEOUT;
const int McpHttpServer::DEFAULT_MAXIMUM_BODY_SIZE;
const int McpHttpServer::DEFAULT_MAXIMUM_CONNECTIONS;

namespace {

const int BACKLOG = 16;

// How often the thread of the server looks if it has to stop
const int ACCEPT_TIMEOUT = 200;

// Time that `stop` gives to the answers that are being written
const int LAST_ANSWERS_TIMEOUT = 500;

}

McpHttpServer::McpHttpServer(const McpDispatcher &dispatcher)
    : dispatcher(dispatcher), endpoint(dispatcher), listener(nullptr), thread(nullptr),
      stopping(false), idleTimeout(DEFAULT_IDLE_TIMEOUT), requestTimeout(DEFAULT_REQUEST_TIMEOUT),
      maximumBodySize(DEFAULT_MAXIMUM_BODY_SIZE), maximumConnections(DEFAULT_MAXIMUM_CONNECTIONS)
{
}

McpHttpServer::~McpHttpServer()
{
    stop();
}

bool
McpHttpServer::start(int port)
{
    if ( isRunning() ) {
        return false;
    }
    listener = new java::net::ServerSocket(port, BACKLOG, java::net::InetAddress::getLoopbackAddress());
    if ( !listener->isBound() ) {
        delete listener;
        listener = nullptr;
        return false;
    }
    listener->setSoTimeout(ACCEPT_TIMEOUT);
    setStopping(false);
    if ( dispatcher.getRequestQueue() != nullptr ) {
        dispatcher.getRequestQueue()->open();
    }
    thread = new java::Thread(this);
    thread->start();
    return true;
}

int
McpHttpServer::getPort() const
{
    return listener == nullptr ? -1 : listener->getLocalPort();
}

void
McpHttpServer::stop()
{
    if ( !isRunning() ) {
        return;
    }
    setStopping(true);
    if ( dispatcher.getRequestQueue() != nullptr ) {
        dispatcher.getRequestQueue()->close();
    }
    thread->join();
    delete thread;
    thread = nullptr;
    delete listener;
    listener = nullptr;

    for ( long i = 0; i < connections.size(); i++ ) {
        connections.get(i)->interruptInput();
    }
    waitForConnections(LAST_ANSWERS_TIMEOUT);
    for ( long i = 0; i < connections.size(); i++ ) {
        connections.get(i)->interruptOutput();
    }
    for ( long i = 0; i < connections.size(); i++ ) {
        delete connections.get(i);
    }
    connections.clear();
    endpoint.closeSessions();
}

void
McpHttpServer::waitForConnections(int milliseconds)
{
    const int STEP = 5;
    for ( int elapsed = 0; elapsed < milliseconds; elapsed += STEP ) {
        deleteFinished();
        if ( connections.isEmpty() ) {
            return;
        }
        java::Thread::sleep(STEP);
    }
}

void
McpHttpServer::run()
{
    while ( !isStopping() ) {
        try {
            /// OWN: ownership passes to a connection in `accept`.
            java::net::Socket *socket = listener->accept();
            deleteFinished();
            if ( socket != nullptr ) {
                accept(socket);
            }
            else {
                // For example, there are no more descriptors: it may pass
                java::Thread::sleep(ACCEPT_TIMEOUT);
            }
        }
        catch ( const java::net::SocketTimeoutException & ) {
            deleteFinished();
        }
    }
}

void
McpHttpServer::accept(java::net::Socket *socket)
{
    if ( connections.size() < maximumConnections ) {
        /// OWN: kept in `connections`.
        McpHttpConnection *connection = new McpHttpConnection(endpoint, socket, idleTimeout,
            requestTimeout, maximumBodySize);
        connections.add(connection);
        connection->start();
        return;
    }
    const java::String text = McpHttpResponse::error(503, "Too many clients").toHttp(true, true);
    try {
        socket->getOutputStream()->write(reinterpret_cast<const unsigned char *>(text.c_str()), 0,
            text.length());
    }
    catch ( const java::Throwable & ) {
        // The client is gone
    }
    delete socket;
}

void
McpHttpServer::deleteFinished()
{
    for ( long i = connections.size() - 1; i >= 0; i-- ) {
        if ( connections.get(i)->isFinished() ) {
            delete connections.remove(i);
        }
    }
}

bool
McpHttpServer::isStopping()
{
    lock.lock();
    const bool result = stopping;
    lock.unlock();
    return result;
}

void
McpHttpServer::setStopping(bool value)
{
    lock.lock();
    stopping = value;
    lock.unlock();
}
