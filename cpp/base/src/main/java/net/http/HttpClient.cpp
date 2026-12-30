#include <cstdlib>

#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Runnable.h"
#include "java/lang/StringBuilder.h"
#include "java/lang/Thread.h"
#include "java/net/ConnectException.h"
#include "java/net/Socket.h"
#include "java/net/http/HttpClient.h"

namespace java {
namespace net {
namespace http {

namespace {

const int BLOCK = 4096;

/**
A line without its end.
@throws IOException when the answer ends in it
*/
/// BORROW: `inputRef`: valid during the call; never deleted here.
java::String
readLine(java::InputStream *inputRef) {
    java::StringBuilder line;
    int value = inputRef->read();
    while ( value != '\n' ) {
        if ( value < 0 ) {
            throw java::IOException("HTTP/1.1 header parser received no bytes");
        }
        line.append(static_cast<char>(value));
        value = inputRef->read();
    }
    const java::String text = line.toString();
    return text.endsWith("\r") ? text.substring(0, text.length() - 1) : text;
}

/**
Adds to `out` the next bytes.
@param count number of bytes, or -1 for all of them
*/
/// BORROW: `inputRef`: valid during the call; never deleted here.
void
readBytes(java::InputStream *inputRef, long count, java::StringBuilder &out) {
    char block[BLOCK];
    long left = count;
    while ( left != 0 ) {
        const int wanted = left < 0 || left > BLOCK ? BLOCK : static_cast<int>(left);
        const int length = inputRef->read(reinterpret_cast<unsigned char *>(block), 0, wanted);
        if ( length < 0 ) {
            if ( left > 0 ) {
                throw java::IOException("fixed content-length: the answer ended too soon");
            }
            return;
        }
        out.append(block, 0, length);
        if ( left > 0 ) {
            left -= length;
        }
    }
}

/// BORROW: `inputRef`: valid during the call; never deleted here.
void
readChunks(java::InputStream *inputRef, java::StringBuilder &out) {
    while ( true ) {
        const java::String line = readLine(inputRef);
        /// BORROW: end of the number inside `line`; valid in this turn of the loop.
        char *endRef = nullptr;
        const long length = std::strtol(line.c_str(), &endRef, 16);
        if ( endRef == line.c_str() || length < 0 ) {
            throw java::IOException("Invalid chunk header");
        }
        if ( length == 0 ) {
            return;
        }
        readBytes(inputRef, length, out);
        readLine(inputRef);
    }
}

/// BORROW: `inputRef`: valid during the call; never deleted here.
HttpResponse
readResponse(java::InputStream *inputRef, const java::String &verb) {
    int status = 0;
    java::String headers;
    do {
        // The answers from 100 to 199 only announce the good one
        const java::String statusLine = readLine(inputRef);
        const int space = statusLine.indexOf(' ');
        status = space < 0 ? 0 : std::atoi(statusLine.substring(space + 1).c_str());
        if ( !statusLine.startsWith("HTTP/1.") || status < 100 ) {
            throw java::IOException(java::String("Invalid status line: \"") + statusLine + "\"");
        }
        java::StringBuilder lines;
        java::String line = readLine(inputRef);
        while ( !line.isEmpty() ) {
            lines.append(line);
            lines.append("\r\n");
            line = readLine(inputRef);
        }
        headers = lines.toString();
    } while ( status < 200 );

    java::StringBuilder body;
    const HttpResponse head(status, headers, java::String());
    if ( !verb.equals("HEAD") && status != 204 && status != 304 ) {
        const java::String length = head.firstHeaderValue("Content-Length");
        if ( head.firstHeaderValue("Transfer-Encoding").toLowerCase().endsWith("chunked") ) {
            readChunks(inputRef, body);
        }
        else {
            readBytes(inputRef, length.isEmpty() ? -1 : std::atol(length.c_str()), body);
        }
    }
    return HttpResponse(status, headers, body.toString());
}

/**
The task of `HttpClient.sendAsync`, which deletes itself.
*/
class AsyncRequest : public java::Runnable {
  private:
    HttpClient client;
    HttpRequest request;
    /// SHARED: counted by its references: the one of this task is released in its destructor.
    java::_CompletionState<HttpResponse> *stateRef;

    AsyncRequest(const AsyncRequest &other);
    AsyncRequest &operator=(const AsyncRequest &other);

    ~AsyncRequest() { stateRef->release(); }

  public:
    /// SHARED: `stateRef`: state counted by its references; this task takes its own one.
    AsyncRequest(const HttpClient &client, const HttpRequest &request,
        java::_CompletionState<HttpResponse> *stateRef) :
        client(client), request(request), stateRef(stateRef)
    {
        stateRef->retain();
    }

    virtual void
    run()
    {
        try {
            const HttpResponse response = client.send(request);
            stateRef->complete(response);
        }
        catch ( const java::Throwable &problem ) {
            stateRef->completeExceptionally(problem.getMessage());
        }
        catch ( ... ) {
            stateRef->completeExceptionally("unknown exception");
        }
        delete this;
    }
};

}

HttpResponse
HttpClient::send(const HttpRequest &request) const {
    const java::String &url = request.uri();
    if ( !url.toLowerCase().startsWith("http://") ) {
        const int colon = url.indexOf(':');
        throw java::IllegalArgumentException(java::String("invalid URI scheme ") +
            (colon < 0 ? url : url.substring(0, colon)));
    }
    const java::String address = url.substring(7);
    int pathAt = 0;
    while ( pathAt < address.length() && address.charAt(pathAt) != '/' && address.charAt(pathAt) != '?' &&
            address.charAt(pathAt) != '#' ) {
        pathAt++;
    }
    const java::String authority = address.substring(0, pathAt);
    java::String path = address.substring(pathAt);
    if ( path.indexOf('#') >= 0 ) {
        path = path.substring(0, path.indexOf('#'));
    }
    if ( !path.startsWith("/") ) {
        path = java::String("/") + path;
    }
    // The port is after the brackets of a numeric address of IPv6
    const int colon = authority.indexOf(':', authority.lastIndexOf(']') + 1);
    java::String host = colon < 0 ? authority : authority.substring(0, colon);
    const int port = colon < 0 ? 80 : std::atoi(authority.substring(colon + 1).c_str());
    if ( host.isEmpty() || port <= 0 || port > 65535 || path.indexOf(' ') >= 0 || path.indexOf('\n') >= 0 ||
         path.indexOf('\r') >= 0 ) {
        throw java::IllegalArgumentException(java::String("unsupported URI ") + url);
    }
    if ( host.startsWith("[") && host.endsWith("]") ) {
        host = host.substring(1, host.length() - 1);
    }

    java::net::Socket socket(host, port);
    if ( !socket.isConnected() ) {
        throw ConnectException(java::String("Can not connect to ") + authority);
    }
    java::StringBuilder text;
    text.append(request.method());
    text.append(" ");
    text.append(path);
    text.append(" HTTP/1.1\r\nConnection: close\r\nHost: ");
    text.append(authority);
    text.append("\r\n");
    if ( !request.getBody().isEmpty() || request.method().equals("POST") || request.method().equals("PUT") ) {
        text.append("Content-Length: ");
        text.append(request.getBody().length());
        text.append("\r\n");
    }
    text.append(request.getHeaders());
    text.append("\r\n");
    text.append(request.getBody());
    const java::String message = text.toString();
    /// BORROW: stream of the socket; valid in this function; never deleted here.
    java::OutputStream *outputRef = socket.getOutputStream();
    outputRef->write(reinterpret_cast<const unsigned char *>(message.c_str()), 0, message.length());
    outputRef->flush();
    return readResponse(socket.getInputStream(), request.method());
}

java::CompletionStage<HttpResponse>
HttpClient::sendAsync(const HttpRequest &request) const {
    /// SHARED: its creation reference is released in this function.
    java::_CompletionState<HttpResponse> *stateRef = new java::_CompletionState<HttpResponse>();
    const java::CompletionStage<HttpResponse> stage(stateRef);
    /// OWN: deletes itself at the end of its `run`.
    AsyncRequest *task = new AsyncRequest(*this, request, stateRef);
    stateRef->release();
#ifdef VITRAL_WITH_POSIX_THREADS
    // The thread goes on after this object ends
    java::Thread thread(task);
    thread.start();
#else
    task->run();
#endif
    return stage;
}

}
}
}
