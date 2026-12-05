#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/net/Socket.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/io/network/WebSocketClient.h"


static int findText(const String& text, const char* needle, int fromIndex = 0)
{
    const char* base = text.c_str();
    const char* p = strstr(base + fromIndex, needle);
    if ( p == 0 ) {
        return -1;
    }
    return ((int)(p - base));
}

WebSocketClient::WebSocketClient(Socket* socket)
    : socket(socket), open(socket != 0 && socket->isConnected())
{
}

WebSocketClient::~WebSocketClient()
{
    close();
    delete socket;
}

WebSocketClient* WebSocketClient::connect(const String& serviceUrl)
{
    ParsedUrl url;
    if ( !parseUrl(serviceUrl, &url) ) {
        return 0;
    }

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

    return new WebSocketClient(socket);
}

BOOLEAN WebSocketClient::readText(String* outPayload)
{
    if ( socket == 0 || !open || outPayload == 0 ) {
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
            *outPayload = message.toString();
            return TRUE;
        }
        inMessage = TRUE;
    }
}

BOOLEAN WebSocketClient::sendClose(int statusCode, const String& reason)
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
        OutputStream* output = socket->getOutputStream();
        output->write(frame, 0, 6 + length);
        output->flush();
        sent = TRUE;
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        sent = FALSE;
    }
#endif
    return sent;
}

void WebSocketClient::close()
{
    open = FALSE;
    if ( socket != 0 ) {
        socket->close();
    }
}

BOOLEAN WebSocketClient::isOpen() const
{
    return open;
}

BOOLEAN WebSocketClient::parseUrl(const String& url, ParsedUrl* outUrl)
{
    const char* prefix = "ws://";
    if ( !extractStringPrefix(url, prefix) ) {
        return FALSE;
    }

    int hostStart = 5;
    int pathStart = url.indexOf('/', hostStart);
    String hostPort;
    if ( pathStart == -1 ) {
        hostPort = url.substring(hostStart);
        outUrl->path = "/";
    }
    else {
        hostPort = url.substring(hostStart, pathStart);
        outUrl->path = url.substring(pathStart);
    }

    int colon = hostPort.indexOf(':');
    if ( colon == -1 ) {
        outUrl->host = hostPort;
        outUrl->port = 80;
    }
    else {
        outUrl->host = hostPort.substring(0, colon);
        outUrl->port = atoi(hostPort.substring(colon + 1).c_str());
    }
    return !outUrl->host.isEmpty() && outUrl->port > 0;
}

BOOLEAN WebSocketClient::extractStringPrefix(const String& text, const char* prefix)
{
    return findText(text, prefix) == 0;
}

BOOLEAN WebSocketClient::readHttpHeader(Socket* socket, String* outHeader)
{
    char buffer[8192];
    int n = 0;
    InputStream* input = socket->getInputStream();
    while ( n < 8191 ) {
        int c = input->read();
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
    *outHeader = String(buffer);
    return TRUE;
}

BOOLEAN WebSocketClient::sendHandshake(Socket* socket, const ParsedUrl& url)
{
    String request = String("GET ") + url.path + " HTTP/1.1\r\n"
        + "Host: " + url.host + "\r\n"
        + "Upgrade: websocket\r\n"
        + "Connection: Upgrade\r\n"
        + "Sec-WebSocketClient-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n"
        + "Sec-WebSocketClient-Version: 13\r\n\r\n";

    OutputStream* output = socket->getOutputStream();
    output->write(((const unsigned char*)(request.c_str())), 0, request.length());
    output->flush();

    String response;
    return readHttpHeader(socket, &response) && findText(response, "101") != -1;
}

BOOLEAN WebSocketClient::readExact(Socket* socket, unsigned char* buffer, int length)
{
    int done = 0;
    InputStream* input = socket->getInputStream();
    while ( done < length ) {
        int n = input->read(buffer, done, length - done);
        if ( n <= 0 ) {
            return FALSE;
        }
        done += n;
    }
    return TRUE;
}

BOOLEAN WebSocketClient::discard(Socket* socket, unsigned long long length)
{
    unsigned char buffer[512];
    while ( length > 0 ) {
        int chunk = length > sizeof(buffer) ? ((int)(sizeof(buffer))) : ((int)(length));
        if ( !readExact(socket, buffer, chunk) ) {
            return FALSE;
        }
        length -= ((unsigned long long)(chunk));
    }
    return TRUE;
}
