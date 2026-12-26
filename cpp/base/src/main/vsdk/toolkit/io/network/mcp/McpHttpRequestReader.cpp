#include <cstring>

#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/System.h"
#include "java/net/SocketTimeoutException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/network/mcp/McpHttpRequestReader.h"

const int McpHttpRequestReader::READ;
const int McpHttpRequestReader::END;

namespace {

const long long NANOS_PER_MILLISECOND = 1000000LL;
const int DRAIN_TIMEOUT = 1000;

// Values of `nextByte` that are not a byte
const int CLOSED = -1;
const int TIMED_OUT = -2;

}

McpHttpRequestReader::McpHttpRequestReader(java::net::Socket &socket, int idleTimeout,
    int requestTimeout, int maximumBodySize)
    : socket(socket), idleTimeout(idleTimeout), requestTimeout(requestTimeout),
      maximumBodySize(maximumBodySize), position(0), limit(0), deadline(0), headSize(0)
{
}

int
McpHttpRequestReader::nextByte()
{
    if ( position >= limit ) {
        const long long left = (deadline - java::System::nanoTime()) / NANOS_PER_MILLISECOND;
        if ( left <= 0 ) {
            return TIMED_OUT;
        }
        socket.setSoTimeout(static_cast<int>(left));
        try {
            const int count = socket.getInputStream()->read(buffer, 0, BUFFER_SIZE);
            if ( count <= 0 ) {
                return CLOSED;
            }
            position = 0;
            limit = count;
        }
        catch ( const java::net::SocketTimeoutException & ) {
            return TIMED_OUT;
        }
    }
    return buffer[position++];
}

/**
Reads a line of the head, without its end, that is CR LF or only LF.
*/
int
McpHttpRequestReader::readLine(java::String &line)
{
    java::StringBuilder text;
    while ( true ) {
        const int c = nextByte();
        if ( c < 0 ) {
            return c == TIMED_OUT ? 408 : END;
        }
        headSize++;
        if ( headSize > MAXIMUM_HEAD_SIZE ) {
            return 431;
        }
        if ( c == '\n' ) {
            break;
        }
        text.append(static_cast<char>(c));
    }
    int length = text.length();
    if ( length > 0 && text.charAt(length - 1) == '\r' ) {
        length--;
        text.setLength(length);
    }
    for ( int i = 0; i < length; i++ ) {
        const unsigned char c = static_cast<unsigned char>(text.charAt(i));
        if ( (c < 0x20 && c != '\t') || c == 0x7F ) {
            return 400;
        }
    }
    line = text.toString();
    return READ;
}

int
McpHttpRequestReader::readHead(McpHttpRequest &request)
{
    request.clear();
    headSize = 0;
    deadline = java::System::nanoTime() + idleTimeout * NANOS_PER_MILLISECOND;
    const int first = nextByte();
    if ( first < 0 ) {
        return END;
    }
    position--;
    deadline = java::System::nanoTime() + requestTimeout * NANOS_PER_MILLISECOND;

    java::String line;
    int status = readLine(line);
    if ( status == READ && line.isEmpty() ) {
        // RFC 9112: an empty line before a request is ignored
        status = readLine(line);
    }
    if ( status == READ ) {
        status = readRequestLine(line, request);
    }
    int count = 0;
    while ( status == READ ) {
        status = readLine(line);
        if ( status != READ || line.isEmpty() ) {
            break;
        }
        count++;
        status = count > MAXIMUM_HEADERS ? 431 : readHeader(line, request);
    }
    return status;
}

int
McpHttpRequestReader::readRequestLine(const java::String &line, McpHttpRequest &request)
{
    const int first = line.indexOf(' ');
    const int second = first < 0 ? -1 : line.indexOf(' ', first + 1);
    if ( second < 0 || line.indexOf(' ', second + 1) >= 0 ) {
        return 400;
    }
    const java::String method = line.substring(0, first);
    const java::String target = line.substring(first + 1, second);
    const java::String version = line.substring(second + 1);
    if ( !isToken(method) || !version.startsWith("HTTP/") || version.length() != 8 ) {
        return 400;
    }
    if ( !version.equals("HTTP/1.1") && !version.equals("HTTP/1.0") ) {
        return 505;
    }
    // Only the origin form: this is not a proxy
    if ( !target.startsWith("/") ) {
        return 400;
    }
    request.setRequestLine(method, target, version.equals("HTTP/1.0"));
    return READ;
}

int
McpHttpRequestReader::readHeader(const java::String &line, McpHttpRequest &request)
{
    // A name with blanks, or a line that continues the last one, are ways to
    // hide a header: RFC 9112 asks to refuse them
    const int colon = line.indexOf(':');
    if ( colon < 0 || !isToken(line.substring(0, colon)) ) {
        return 400;
    }
    request.addHeader(line.substring(0, colon).toLowerCase(), line.substring(colon + 1).trim());
    return READ;
}

int
McpHttpRequestReader::readBody(McpHttpRequest &request)
{
    const int lengths = request.countHeader("content-length");
    const int encodings = request.countHeader("transfer-encoding");
    if ( lengths > 1 || encodings > 1 || (lengths > 0 && encodings > 0) ) {
        return 400;
    }
    if ( lengths == 0 && encodings == 0 ) {
        return request.getMethod().equals("POST") ? 411 : READ;
    }
    int length = 0;
    if ( encodings > 0 ) {
        if ( !request.getHeader("transfer-encoding").equalsIgnoreCase("chunked") ) {
            return 501;
        }
    }
    else {
        length = parseLength(request.getHeader("content-length"), 10);
        if ( length < 0 ) {
            return 400;
        }
        if ( length > maximumBodySize ) {
            return 413;
        }
    }
    if ( request.countHeader("expect") > 0 ) {
        if ( !request.getHeader("expect").equalsIgnoreCase("100-continue") ) {
            return 417;
        }
        if ( position >= limit ) {
            const char *const CONTINUE = "HTTP/1.1 100 Continue\r\n\r\n";
            socket.getOutputStream()->write(reinterpret_cast<const unsigned char *>(CONTINUE), 0,
                static_cast<int>(std::strlen(CONTINUE)));
        }
    }
    java::StringBuilder body;
    const int status = encodings > 0 ? readChunks(body) : readBytes(body, length);
    if ( status == READ ) {
        request.setBody(body.toString());
    }
    return status;
}

int
McpHttpRequestReader::readBytes(java::StringBuilder &out, int count)
{
    int left = count;
    while ( left > 0 ) {
        const int c = nextByte();
        if ( c < 0 ) {
            return c == TIMED_OUT ? 408 : END;
        }
        position--;
        const int available = limit - position < left ? limit - position : left;
        if ( std::memchr(buffer + position, 0, static_cast<size_t>(available)) != nullptr ) {
            // It is not in any JSON text, and it would end the string
            return 400;
        }
        out.append(reinterpret_cast<const char *>(buffer), position, available);
        position += available;
        left -= available;
    }
    return READ;
}

int
McpHttpRequestReader::readChunks(java::StringBuilder &out)
{
    // The lines of the chunks and the last headers have their own limit
    headSize = 0;
    java::String line;
    while ( true ) {
        int status = readLine(line);
        if ( status != READ ) {
            return status;
        }
        const int extension = line.indexOf(';');
        const int length = parseLength((extension < 0 ? line : line.substring(0, extension)).trim(), 16);
        if ( length < 0 ) {
            return 400;
        }
        if ( length == 0 ) {
            break;
        }
        if ( length > maximumBodySize - out.length() ) {
            return 413;
        }
        status = readBytes(out, length);
        if ( status == READ ) {
            status = readLine(line);
        }
        if ( status != READ ) {
            return status;
        }
        if ( !line.isEmpty() ) {
            return 400;
        }
        // A chunk pays for its line: many small ones are not an attack
        headSize = headSize > length ? headSize - length : 0;
    }
    int status = READ;
    do {
        status = readLine(line);
    } while ( status == READ && !line.isEmpty() );
    return status;
}

void
McpHttpRequestReader::drain()
{
    deadline = java::System::nanoTime() + DRAIN_TIMEOUT * NANOS_PER_MILLISECOND;
    while ( nextByte() >= 0 ) {
        position = limit;
    }
}

bool
McpHttpRequestReader::isToken(const java::String &text)
{
    for ( int i = 0; i < text.length(); i++ ) {
        const char c = text.charAt(i);
        const bool isAlphanumeric = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9');
        if ( !isAlphanumeric && std::strchr("!#$%&'*+-.^_`|~", c) == nullptr ) {
            return false;
        }
    }
    return !text.isEmpty();
}

/**
@return the number, limited to a value over any acceptable length, or -1 if
the text is not only digits of the base
*/
int
McpHttpRequestReader::parseLength(const java::String &text, int base)
{
    const int MANY = 0x7FFFFFFF;
    long long value = 0;
    for ( int i = 0; i < text.length(); i++ ) {
        const char c = text.charAt(i);
        int digit;
        if ( c >= '0' && c <= '9' ) {
            digit = c - '0';
        }
        else if ( base == 16 && c >= 'a' && c <= 'f' ) {
            digit = c - 'a' + 10;
        }
        else if ( base == 16 && c >= 'A' && c <= 'F' ) {
            digit = c - 'A' + 10;
        }
        else {
            return -1;
        }
        value = value * base + digit;
        if ( value > MANY ) {
            value = MANY;
        }
    }
    return text.isEmpty() ? -1 : static_cast<int>(value);
}
