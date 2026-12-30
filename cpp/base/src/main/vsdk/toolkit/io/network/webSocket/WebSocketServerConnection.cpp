#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/Throwable.h"
#include "java/security/MessageDigest.h"
#include "java/util/ArrayList.txx"
#include "java/util/Base64.h"
#include "vsdk/toolkit/io/network/webSocket/WebSocketAccessPolicy.h"
#include "vsdk/toolkit/io/network/webSocket/WebSocketMessageHandler.h"
#include "vsdk/toolkit/io/network/webSocket/WebSocketServerConnection.h"

const int WebSocketServerConnection::MAXIMUM_MESSAGE_SIZE;

WebSocketServerConnection::WebSocketServerConnection(WebSocketMessageHandler &handler,
    const WebSocketAccessPolicy &policy, java::net::Socket *socket)
    : handler(handler), policy(policy), socket(socket), thread(this), finished(false)
{
}

WebSocketServerConnection::~WebSocketServerConnection()
{
    interrupt();
    thread.join();
    delete socket;
}

void
WebSocketServerConnection::start()
{
    thread.start();
}

bool
WebSocketServerConnection::isFinished()
{
    lock.lock();
    const bool result = finished;
    lock.unlock();
    return result;
}

void
WebSocketServerConnection::interrupt()
{
    lock.lock();
    if ( !finished ) {
        socket->shutdownInput();
        socket->shutdownOutput();
    }
    lock.unlock();
}

void
WebSocketServerConnection::run()
{
    try {
        if ( shakeHands() ) {
            serve();
        }
    }
    catch ( const java::Throwable & ) {
        // The client is gone
    }
    lock.lock();
    finished = true;
    socket->close();
    lock.unlock();
}

java::String
WebSocketServerConnection::acceptKeyOf(const java::String &secWebSocketKey)
{
    const java::String text = secWebSocketKey + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    unsigned char hash[20];
    /// OWN: deleted in this function.
    java::MessageDigest *digest = java::MessageDigest::getInstance("SHA-1");
    digest->update(reinterpret_cast<const unsigned char *>(text.c_str()), 0, text.length());
    digest->digest(hash, 0, sizeof(hash));
    delete digest;
    return java::Base64::getEncoder().encodeToString(hash, sizeof(hash));
}

java::String
WebSocketServerConnection::headerValueOf(const java::String &header, const java::String &name)
{
    const java::String prefix = name.toLowerCase() + ":";
    int start = 0;
    while ( start < header.length() ) {
        int end = header.indexOf('\n', start);
        if ( end < 0 ) {
            end = header.length();
        }
        const java::String line = header.substring(start, end).trim();
        if ( line.toLowerCase().startsWith(prefix.c_str()) ) {
            return line.substring(prefix.length()).trim();
        }
        start = end + 1;
    }
    return java::String();
}

bool
WebSocketServerConnection::readHeader(java::String &header)
{
    char text[MAXIMUM_HEADER_SIZE + 1];
    int size = 0;
    while ( size < MAXIMUM_HEADER_SIZE ) {
        const int value = socket->getInputStream()->read();
        if ( value <= 0 ) {
            return false;
        }
        text[size] = static_cast<char>(value);
        size++;
        if ( size >= 4 && text[size - 4] == '\r' && text[size - 3] == '\n' && text[size - 2] == '\r' &&
            text[size - 1] == '\n' ) {
            text[size] = '\0';
            header = java::String(text);
            return true;
        }
    }
    return false;
}

bool
WebSocketServerConnection::shakeHands()
{
    socket->setSoTimeout(HANDSHAKE_TIMEOUT);
    java::String header;
    if ( !readHeader(header) ) {
        return false;
    }
    const int targetStart = header.indexOf(' ') + 1;
    const int targetEnd = header.indexOf(' ', targetStart);
    const java::String key = headerValueOf(header, "Sec-WebSocket-Key");
    if ( !header.startsWith("GET ") || targetEnd < 0 || key.length() == 0 ||
        !headerValueOf(header, "Upgrade").toLowerCase().equals("websocket") ||
        !headerValueOf(header, "Sec-WebSocket-Version").equals("13") ) {
        write("HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
        return false;
    }
    if ( !policy.accepts(header.substring(targetStart, targetEnd), headerValueOf(header, "Origin")) ) {
        write("HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
        return false;
    }
    write(java::String("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n") +
        "Sec-WebSocket-Accept: " + acceptKeyOf(key) + "\r\n\r\n");
    socket->setSoTimeout(0);
    return true;
}

void
WebSocketServerConnection::serve()
{
    java::ArrayList<unsigned char> message;
    bool isInMessage = false;
    int statusCode = 0;
    while ( statusCode == 0 ) {
        statusCode = readFrame(message, isInMessage);
    }
    if ( statusCode > 0 ) {
        sendClose(statusCode);
    }
}

bool
WebSocketServerConnection::readExactly(unsigned char *bytesRef, int length)
{
    int done = 0;
    while ( done < length ) {
        const int count = socket->getInputStream()->read(bytesRef, done, length - done);
        if ( count <= 0 ) {
            return false;
        }
        done += count;
    }
    return true;
}

// -1 is a client that is gone: there is nobody to tell it to
int
WebSocketServerConnection::readFrame(java::ArrayList<unsigned char> &message, bool &isInMessage)
{
    unsigned char start[2];
    if ( !readExactly(start, 2) ) {
        return -1;
    }
    const bool isLast = (start[0] & 0x80) != 0;
    const int opcode = start[0] & 0x0F;
    const bool isControl = opcode >= CLOSE;
    const bool isMasked = (start[1] & 0x80) != 0;
    const bool isMessage = opcode == (isInMessage ? CONTINUATION : TEXT);
    if ( !isMasked || (start[0] & 0x70) != 0 || (isControl && !isLast) ) {
        return PROTOCOL_ERROR;
    }
    if ( !isControl && !isMessage ) {
        return opcode == TEXT || opcode == CONTINUATION ? PROTOCOL_ERROR : UNSUPPORTED_DATA;
    }

    java::ArrayList<unsigned char> payload;
    const int statusCode = readPayload(isControl, start[1] & 0x7F, payload);
    if ( statusCode != 0 ) {
        return statusCode;
    }
    if ( opcode == CLOSE ) {
        return NORMAL_CLOSURE;
    }
    if ( opcode == PING ) {
        sendFrame(PONG, payload.size() > 0 ? &payload.get(0) : start, static_cast<int>(payload.size()));
    }
    if ( isControl ) {
        return 0;
    }

    if ( message.size() + payload.size() > MAXIMUM_MESSAGE_SIZE ) {
        return MESSAGE_TOO_BIG;
    }
    for ( long i = 0; i < payload.size(); i++ ) {
        message.add(payload.get(i));
    }
    isInMessage = !isLast;
    if ( isLast ) {
        message.add(0);
        const java::String text(reinterpret_cast<const char *>(&message.get(0)));
        message.clear();
        const java::String answer = handler.handleText(text);
        if ( answer.length() > 0 ) {
            sendFrame(TEXT, reinterpret_cast<const unsigned char *>(answer.c_str()), answer.length());
        }
    }
    return 0;
}

int
WebSocketServerConnection::readPayload(bool isControl, int size, java::ArrayList<unsigned char> &payload)
{
    unsigned long long length = static_cast<unsigned long long>(size);
    if ( isControl && size > MAXIMUM_CONTROL_SIZE ) {
        return PROTOCOL_ERROR;
    }
    if ( size > MAXIMUM_CONTROL_SIZE ) {
        unsigned char extended[8];
        const int bytes = size == 126 ? 2 : 8;
        if ( !readExactly(extended, bytes) ) {
            return -1;
        }
        length = 0;
        for ( int i = 0; i < bytes; i++ ) {
            length = (length << 8) | extended[i];
        }
    }
    if ( length > static_cast<unsigned long long>(MAXIMUM_MESSAGE_SIZE) ) {
        return MESSAGE_TOO_BIG;
    }
    unsigned char mask[4];
    if ( !readExactly(mask, 4) ) {
        return -1;
    }
    for ( unsigned long long i = 0; i < length; i++ ) {
        payload.add(0);
    }
    if ( length > 0 && !readExactly(&payload.get(0), static_cast<int>(length)) ) {
        return -1;
    }
    for ( long i = 0; i < payload.size(); i++ ) {
        payload.set(i, static_cast<unsigned char>(payload.get(i) ^ mask[i % 4]));
    }
    return 0;
}

// In one write, so that the system does not send it in parts that wait for the
// client
void
WebSocketServerConnection::sendFrame(int opcode, const unsigned char *bytesRef, int length)
{
    java::ArrayList<unsigned char> frame;
    frame.add(static_cast<unsigned char>(0x80 | opcode));
    if ( length <= MAXIMUM_CONTROL_SIZE ) {
        frame.add(static_cast<unsigned char>(length));
    }
    else {
        const int bytes = length < 65536 ? 2 : 8;
        frame.add(static_cast<unsigned char>(bytes == 2 ? 126 : 127));
        for ( int i = bytes - 1; i >= 0; i-- ) {
            frame.add(static_cast<unsigned char>((static_cast<unsigned long long>(length) >> (8 * i)) & 0xFF));
        }
    }
    for ( int i = 0; i < length; i++ ) {
        frame.add(bytesRef[i]);
    }
    socket->getOutputStream()->write(&frame.get(0), 0, static_cast<int>(frame.size()));
}

void
WebSocketServerConnection::sendClose(int statusCode)
{
    const unsigned char code[2] = {static_cast<unsigned char>(statusCode >> 8),
        static_cast<unsigned char>(statusCode & 0xFF)};
    sendFrame(CLOSE, code, 2);
}

void
WebSocketServerConnection::write(const java::String &text)
{
    socket->getOutputStream()->write(reinterpret_cast<const unsigned char *>(text.c_str()), 0, text.length());
}
