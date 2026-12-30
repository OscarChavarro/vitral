#include <stdlib.h>

#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Runnable.h"
#include "java/lang/StringBuilder.h"
#include "java/lang/Thread.h"
#include "java/net/ConnectException.h"
#include "java/net/Socket.h"
#include "java/net/http/HttpClient.h"

enum { BLOCK = 512 };

/**
A line without its end.
@throws IOException when the answer ends in it
*/
/// BORROW: `inputRef`: valid during the call; never deleted here.
static String
readLine(InputStream *inputRef) {
    StringBuilder line;
    int value = inputRef->read();
    while ( value != '\n' ) {
        if ( value < 0 ) {
            throw IOException("HTTP/1.1 header parser received no bytes");
        }
        line.append(((char)(value)));
        value = inputRef->read();
    }
    const String text = line.toString();
    return text.endsWith("\r") ? text.substring(0, text.length() - 1) : text;
}

/**
Adds to `out` the next bytes.
@param count number of bytes, or -1 for all of them
*/
/// BORROW: `inputRef`: valid during the call; never deleted here.
static void
readBytes(InputStream *inputRef, long count, StringBuilder &out) {
    char block[BLOCK];
    long left = count;
    while ( left != 0 ) {
        const int wanted = left < 0 || left > BLOCK ? BLOCK : ((int)(left));
        const int length = inputRef->read(((unsigned char *)(block)), 0, wanted);
        if ( length < 0 ) {
            if ( left > 0 ) {
                throw IOException("fixed content-length: the answer ended too soon");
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
static void
readChunks(InputStream *inputRef, StringBuilder &out) {
    while ( TRUE ) {
        const String line = readLine(inputRef);
        /// BORROW: end of the number inside `line`; valid in this turn of the loop.
        char *endRef = NULL;
        const long length = strtol(line.c_str(), &endRef, 16);
        if ( endRef == line.c_str() || length < 0 ) {
            throw IOException("Invalid chunk header");
        }
        if ( length == 0 ) {
            return;
        }
        readBytes(inputRef, length, out);
        readLine(inputRef);
    }
}

/// BORROW: `inputRef`: valid during the call; never deleted here.
static HttpResponse
readResponse(InputStream *inputRef, const String &verb) {
    int status = 0;
    String headers;
    do {
        // The answers from 100 to 199 only announce the good one
        const String statusLine = readLine(inputRef);
        const int space = statusLine.indexOf(' ');
        status = space < 0 ? 0 : atoi(statusLine.substring(space + 1).c_str());
        if ( !statusLine.startsWith("HTTP/1.") || status < 100 ) {
            throw IOException(String("Invalid status line: \"") + statusLine + "\"");
        }
        StringBuilder lines;
        String line = readLine(inputRef);
        while ( !line.isEmpty() ) {
            lines.append(line);
            lines.append("\r\n");
            line = readLine(inputRef);
        }
        headers = lines.toString();
    } while ( status < 200 );

    StringBuilder body;
    const HttpResponse head(status, headers, String());
    if ( !verb.equals("HEAD") && status != 204 && status != 304 ) {
        const String length = head.firstHeaderValue("Content-Length");
        if ( head.firstHeaderValue("Transfer-Encoding").toLowerCase().endsWith("chunked") ) {
            readChunks(inputRef, body);
        }
        else {
            readBytes(inputRef, length.isEmpty() ? -1 : atol(length.c_str()), body);
        }
    }
    return HttpResponse(status, headers, body.toString());
}

/**
The task of `HttpClient.sendAsync`, which deletes itself.
*/
class _AsyncHttpRequest : public Runnable {
  private:
    HttpClient client;
    HttpRequest request;
    SharedPointer<_CompletionState<HttpResponse> > state;

    _AsyncHttpRequest(const _AsyncHttpRequest &other);
    _AsyncHttpRequest &operator=(const _AsyncHttpRequest &other);

  public:
    _AsyncHttpRequest(const HttpClient &client, const HttpRequest &request,
        const SharedPointer<_CompletionState<HttpResponse> > &state) :
        client(client), request(request), state(state)
    {
    }

    virtual void
    run()
    {
        try {
            const HttpResponse response = client.send(request);
            state->complete(response);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const Throwable &problem ) {
            state->completeExceptionally(problem.getMessage());
        }
        catch ( ... ) {
            state->completeExceptionally("unknown exception");
        }
#endif
        delete this;
    }
};

HttpResponse
HttpClient::send(const HttpRequest &request) const {
    const String &url = request.uri();
    if ( !url.toLowerCase().startsWith("http://") ) {
        const int colon = url.indexOf(':');
        throw IllegalArgumentException(String("invalid URI scheme ") +
            (colon < 0 ? url : url.substring(0, colon)));
    }
    const String address = url.substring(7);
    int pathAt = 0;
    while ( pathAt < address.length() && address.charAt(pathAt) != '/' && address.charAt(pathAt) != '?' &&
            address.charAt(pathAt) != '#' ) {
        pathAt++;
    }
    const String authority = address.substring(0, pathAt);
    String path = address.substring(pathAt);
    if ( path.indexOf('#') >= 0 ) {
        path = path.substring(0, path.indexOf('#'));
    }
    if ( !path.startsWith("/") ) {
        path = String("/") + path;
    }
    // The port is after the brackets of a numeric address of IPv6
    const int colon = authority.indexOf(':', authority.lastIndexOf(']') + 1);
    String host = colon < 0 ? authority : authority.substring(0, colon);
    const int port = colon < 0 ? 80 : atoi(authority.substring(colon + 1).c_str());
    if ( host.isEmpty() || port <= 0 || port > 65535 || path.indexOf(' ') >= 0 || path.indexOf('\n') >= 0 ||
         path.indexOf('\r') >= 0 ) {
        throw IllegalArgumentException(String("unsupported URI ") + url);
    }
    if ( host.startsWith("[") && host.endsWith("]") ) {
        host = host.substring(1, host.length() - 1);
    }

    Socket socket(host, port);
    if ( !socket.isConnected() ) {
        throw ConnectException(String("Can not connect to ") + authority);
    }
    StringBuilder text;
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
    const String message = text.toString();
    /// BORROW: stream of the socket; valid in this function; never deleted here.
    OutputStream *outputRef = socket.getOutputStream();
    outputRef->write(((const unsigned char *)(message.c_str())), 0, message.length());
    outputRef->flush();
    return readResponse(socket.getInputStream(), request.method());
}

CompletionStage<HttpResponse>
HttpClient::sendAsync(const HttpRequest &request) const {
    SharedPointer<_CompletionState<HttpResponse> > state(new _CompletionState<HttpResponse>());
    const CompletionStage<HttpResponse> stage(state);
    /// OWN: deletes itself at the end of its `run`.
    _AsyncHttpRequest *task = new _AsyncHttpRequest(*this, request, state);
#ifndef VITRAL_WITHOUT_PTHREADS
    // The thread goes on after this object ends
    Thread thread(task);
    thread.start();
#else
    task->run();
#endif
    return stage;
}
