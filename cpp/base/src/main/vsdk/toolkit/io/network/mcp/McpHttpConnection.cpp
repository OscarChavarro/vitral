#include "java/io/OutputStream.h"
#include "java/lang/Throwable.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/network/mcp/McpHttpConnection.h"

McpHttpConnection::McpHttpConnection(McpHttpEndpoint &endpoint, java::net::Socket *socket,
    int idleTimeout, int requestTimeout, int maximumBodySize)
    : endpoint(endpoint), socket(socket),
      reader(*socket, idleTimeout, requestTimeout, maximumBodySize), thread(this), finished(false)
{
}

McpHttpConnection::~McpHttpConnection()
{
    thread.join();
    delete socket;
}

void
McpHttpConnection::start()
{
    thread.start();
}

void
McpHttpConnection::run()
{
    try {
        serve();
    }
    catch ( const java::Throwable & ) {
        // The client is gone while its answer is written
    }
    lock.lock();
    finished = true;
    socket->close();
    lock.unlock();
}

void
McpHttpConnection::serve()
{
    while ( serveRequest() ) {
    }
}

/**
@return false when the connection ends
*/
bool
McpHttpConnection::serveRequest()
{
    McpHttpRequest request;
    int status = reader.readHead(request);
    if ( status == McpHttpRequestReader::END ) {
        return false;
    }
    bool isRefused = false;
    McpHttpResponse response(McpHttpEndpoint::ACCEPTED);
    if ( status == McpHttpRequestReader::READ ) {
        response = endpoint.checkHead(request);
        isRefused = response.getStatus() != McpHttpEndpoint::ACCEPTED;
        if ( !isRefused ) {
            status = reader.readBody(request);
            if ( status == McpHttpRequestReader::END ) {
                return false;
            }
        }
    }
    const bool isWrong = status != McpHttpRequestReader::READ;
    if ( isWrong ) {
        response = McpHttpResponse::error(status, "The HTTP request can not be read");
    }
    else if ( !isRefused ) {
        response = endpoint.answer(request);
    }

    // After an error the place of the next request may not be known
    const bool isUnread = isWrong || (isRefused && request.hasBody());
    const bool isLast = isUnread || request.isLast();
    write(response, isLast, !request.getMethod().equals("HEAD"));
    if ( isLast ) {
        socket->shutdownOutput();
        reader.drain();
    }
    return !isLast;
}

void
McpHttpConnection::write(const McpHttpResponse &response, bool isLast, bool withBody)
{
    const java::String text = response.toHttp(isLast, withBody);
    /// BORROW: stream of `socket`; valid in this function; never deleted here.
    java::OutputStream *outputRef = socket->getOutputStream();
    outputRef->write(reinterpret_cast<const unsigned char *>(text.c_str()), 0, text.length());
    outputRef->flush();
}

bool
McpHttpConnection::isFinished()
{
    lock.lock();
    const bool result = finished;
    lock.unlock();
    return result;
}

void
McpHttpConnection::interruptInput()
{
    lock.lock();
    if ( !finished ) {
        socket->shutdownInput();
    }
    lock.unlock();
}

void
McpHttpConnection::interruptOutput()
{
    lock.lock();
    if ( !finished ) {
        socket->shutdownOutput();
    }
    lock.unlock();
}
