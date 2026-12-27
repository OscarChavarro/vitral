#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/net/Socket.h"
#include "java/lang/StringBuilder.h"
#include "java/net/http/_WebSocketConnection.h"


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

_WebSocketConnection::_WebSocketConnection(Socket* socket)
    : socket(socket), open(socket != 0 && socket->isConnected()),
      closeStatusCode(1006), closeReason()
{
}

_WebSocketConnection::~_WebSocketConnection()
{
    close();
    delete socket;
}

_WebSocketConnection* _WebSocketConnection::connect(const String& serviceUrl)
{
    ParsedUrl url;
    if ( !parseUrl(serviceUrl, &url) ) {
        return 0;
    }

    /// OWN: deleted in this function, handed to `socket`.
    Socket* socket = new Socket(url.host, url.port);
    if ( !socket->isConnected() ) {
        delete socket;
        return 0;
    }

    BOOLEAN handshakeOk = FALSE;
    try {
        handshakeOk = sendHandshake(socket, url);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        handshakeOk = FALSE;
    }
#endif
    if ( !handshakeOk ) {
        delete socket;
        return 0;
    }

    return new _WebSocketConnection(socket);
}

BOOLEAN _WebSocketConnection::readText(String* outPayloadRef)
{
    if ( socket == 0 || !open || outPayloadRef == 0 ) {
        return FALSE;
    }

    // A message is a text frame and its continuation frames, up to the one
    // marked as the last (FIN); the other frames (pings and pongs) are skipped
    StringBuilder message;
    BOOLEAN inMessage = FALSE;
    while ( TRUE ) {
        unsigned char header[2];
        if ( !readExact(socket, header, 2) ) {
            open = FALSE;
            return FALSE;
        }

        BOOLEAN last = (header[0] & 0x80) != 0;
        int opcode = header[0] & 0x0F;
        BOOLEAN masked = (header[1] & 0x80) != 0;
        unsigned long long payloadLen = header[1] & 0x7F;

        if ( payloadLen == 126 ) {
            unsigned char ext[2];
            if ( !readExact(socket, ext, 2) ) {
                open = FALSE;
                return FALSE;
            }
            payloadLen = (((unsigned long long)(ext[0])) << 8) | ext[1];
        }
        else if ( payloadLen == 127 ) {
            unsigned char ext[8];
            if ( !readExact(socket, ext, 8) ) {
                open = FALSE;
                return FALSE;
            }
            payloadLen = 0;
            int i;
            for ( i = 0; i < 8; i++ ) {
                payloadLen = (payloadLen << 8) | ext[i];
            }
        }

        unsigned char mask[4] = {0, 0, 0, 0};
        if ( masked && !readExact(socket, mask, 4) ) {
            open = FALSE;
            return FALSE;
        }

        if ( opcode == 8 ) {
            // The code and the reason are optional, and at most 125 bytes
            closeStatusCode = 1005;
            unsigned char closing[126];
            if ( payloadLen >= 2 && payloadLen <= 125 && readExact(socket, closing, (int)payloadLen) ) {
                unsigned long long j;
                for ( j = 0; j < payloadLen; j++ ) {
                    closing[j] = (unsigned char)(closing[j] ^ mask[j % 4]);
                }
                closing[payloadLen] = '\0';
                closeStatusCode = closing[0] * 256 + closing[1];
                closeReason = String((const char*)(closing + 2));
            }
            open = FALSE;
            return FALSE;
        }
        BOOLEAN text = (opcode == 1 && !inMessage) || (opcode == 0 && inMessage);
        if ( !text || payloadLen > 1024 * 1024 ) {
            if ( !discard(socket, payloadLen) ) {
                open = FALSE;
                return FALSE;
            }
            continue;
        }

        /// OWN: deleted in this function.
        char* payload = new char[((size_t)(payloadLen)) + 1];
        if ( !readExact(socket, (unsigned char*)payload, (int)payloadLen) ) {
            delete[] payload;
            open = FALSE;
            return FALSE;
        }
        unsigned long long i;
        for ( i = 0; i < payloadLen; i++ ) {
            if ( masked ) {
                payload[i] = (char)(payload[i] ^ mask[i % 4]);
            }
        }
        payload[payloadLen] = '\0';
        message.append(payload);
        delete[] payload;
        if ( last ) {
            *outPayloadRef = message.toString();
            return TRUE;
        }
        inMessage = TRUE;
    }
}

BOOLEAN _WebSocketConnection::sendClose(int statusCode, const String& reason)
{
    if ( socket == 0 || !open ) {
        return FALSE;
    }

    // The frames of a client are masked: a zero mask leaves the payload
    // (the status code and the reason) as it is
    int length = 2 + reason.length();
    if ( length > 125 ) {
        length = 125;
    }
    unsigned char frame[6 + 125];
    frame[0] = 0x88;
    frame[1] = (unsigned char)(0x80 | length);
    frame[2] = frame[3] = frame[4] = frame[5] = 0;
    frame[6] = (unsigned char)((statusCode >> 8) & 0xFF);
    frame[7] = (unsigned char)(statusCode & 0xFF);
    memcpy(frame + 8, reason.c_str(), length - 2);

    BOOLEAN sent = FALSE;
    try {
        /// BORROW: result of `Socket::getOutputStream`; valid in this function; never deleted here.
        OutputStream* outputRef = socket->getOutputStream();
        outputRef->write(frame, 0, 6 + length);
        outputRef->flush();
        sent = TRUE;
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        sent = FALSE;
    }
#endif
    return sent;
}

BOOLEAN _WebSocketConnection::sendMessage(BOOLEAN isText, const unsigned char* bytesRef, int length)
{
    if ( socket == 0 || !open || length < 0 ) {
        return FALSE;
    }

    // With a zero mask, as in `sendClose`
    unsigned char header[14];
    int size = 2;
    header[0] = isText ? 0x81 : 0x82;
    if ( length < 126 ) {
        header[1] = (unsigned char)(0x80 | length);
    }
    else if ( (long)length < 65536L ) {
        header[1] = 0x80 | 126;
        header[2] = (unsigned char)(length >> 8);
        header[3] = (unsigned char)(length & 0xFF);
        size = 4;
    }
    else {
        header[1] = 0x80 | 127;
        int i;
        for ( i = 0; i < 8; i++ ) {
            header[2 + i] = i < 4 ? 0 : (unsigned char)(((unsigned long)length >> (56 - 8 * i)) & 0xFF);
        }
        size = 10;
    }
    memset(header + size, 0, 4);
    size += 4;

    BOOLEAN sent = FALSE;
    try {
        /// BORROW: result of `Socket::getOutputStream`; valid in this function; never deleted here.
        OutputStream* outputRef = socket->getOutputStream();
        outputRef->write(header, 0, size);
        outputRef->write(bytesRef, 0, length);
        outputRef->flush();
        sent = TRUE;
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        sent = FALSE;
    }
#endif
    return sent;
}

int _WebSocketConnection::getCloseStatusCode() const
{
    return closeStatusCode;
}

const String& _WebSocketConnection::getCloseReason() const
{
    return closeReason;
}

void _WebSocketConnection::close()
{
    open = FALSE;
    if ( socket != 0 ) {
        socket->close();
    }
}

BOOLEAN _WebSocketConnection::isOpen() const
{
    return open;
}

BOOLEAN _WebSocketConnection::parseUrl(const String& url, ParsedUrl* outUrlRef)
{
    /// BORROW: string constant; valid in this function; never deleted here.
    const char* prefixRef = "ws://";
    if ( !extractStringPrefix(url, prefixRef) ) {
        return FALSE;
    }

    int hostStart = 5;
    int pathStart = url.indexOf('/', hostStart);
    String hostPort;
    if ( pathStart == -1 ) {
        hostPort = url.substring(hostStart);
        outUrlRef->path = "/";
    }
    else {
        hostPort = url.substring(hostStart, pathStart);
        outUrlRef->path = url.substring(pathStart);
    }

    int colon = hostPort.indexOf(':');
    if ( colon == -1 ) {
        outUrlRef->host = hostPort;
        outUrlRef->port = 80;
    }
    else {
        outUrlRef->host = hostPort.substring(0, colon);
        outUrlRef->port = atoi(hostPort.substring(colon + 1).c_str());
    }
    return !outUrlRef->host.isEmpty() && outUrlRef->port > 0;
}

BOOLEAN _WebSocketConnection::extractStringPrefix(const String& text, const char* prefixRef)
{
    return findText(text, prefixRef) == 0;
}

BOOLEAN _WebSocketConnection::readHttpHeader(Socket* socketRef, String* outHeaderRef)
{
    char buffer[8192];
    int n = 0;
    /// BORROW: result of `Socket::getInputStream`; valid in this function; never deleted here.
    InputStream* inputRef = socketRef->getInputStream();
    while ( n < 8191 ) {
        int c = inputRef->read();
        if ( c < 0 ) {
            return FALSE;
        }
        buffer[n++] = ((char)(c));
        if ( n >= 4 && buffer[n - 4] == '\r' && buffer[n - 3] == '\n' &&
             buffer[n - 2] == '\r' && buffer[n - 1] == '\n' ) {
            break;
        }
    }
    buffer[n] = '\0';
    *outHeaderRef = String(buffer);
    return TRUE;
}

BOOLEAN _WebSocketConnection::sendHandshake(Socket* socketRef, const ParsedUrl& url)
{
    String request = String("GET ") + url.path + " HTTP/1.1\r\n"
        + "Host: " + url.host + "\r\n"
        + "Upgrade: websocket\r\n"
        + "Connection: Upgrade\r\n"
        + "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n"
        + "Sec-WebSocket-Version: 13\r\n\r\n";

    /// BORROW: result of `Socket::getOutputStream`; valid in this function; never deleted here.
    OutputStream* outputRef = socketRef->getOutputStream();
    outputRef->write(((const unsigned char*)(request.c_str())), 0, request.length());
    outputRef->flush();

    String response;
    return readHttpHeader(socketRef, &response) && findText(response, "101") != -1;
}

BOOLEAN _WebSocketConnection::readExact(Socket* socketRef, unsigned char* bufferRef, int length)
{
    int done = 0;
    /// BORROW: result of `Socket::getInputStream`; valid in this function; never deleted here.
    InputStream* inputRef = socketRef->getInputStream();
    while ( done < length ) {
        int n = inputRef->read(bufferRef, done, length - done);
        if ( n <= 0 ) {
            return FALSE;
        }
        done += n;
    }
    return TRUE;
}

BOOLEAN _WebSocketConnection::discard(Socket* socketRef, unsigned long long length)
{
    unsigned char buffer[512];
    while ( length > 0 ) {
        int chunk = length > sizeof(buffer) ? ((int)(sizeof(buffer))) : ((int)(length));
        if ( !readExact(socketRef, buffer, chunk) ) {
            return FALSE;
        }
        length -= ((unsigned long long)(chunk));
    }
    return TRUE;
}
