#include "java/lang/IllegalArgumentException.h"
#include "java/net/http/HttpRequest.h"

namespace java {
namespace net {
namespace http {

namespace {

/// @return true for a name of a header or a method (a `token` of RFC 7230)
bool
isToken(const java::String &text) {
    for ( int i = 0; i < text.length(); i++ ) {
        const char c = text.charAt(i);
        if ( !(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') && !(c >= '0' && c <= '9') &&
             java::String("!#$%&'*+-.^_`|~").indexOf(c) < 0 ) {
            return false;
        }
    }
    return !text.isEmpty();
}

/// @return true for the value of a header, that has no control characters: a
/// line break would let it add other headers
bool
isHeaderValue(const java::String &text) {
    for ( int i = 0; i < text.length(); i++ ) {
        const unsigned char c = static_cast<unsigned char>(text.charAt(i));
        if ( (c < ' ' && c != '\t') || c == 0x7F ) {
            return false;
        }
    }
    return true;
}

}

HttpRequest &
HttpRequest::header(const java::String &name, const java::String &value) {
    if ( !isToken(name) ) {
        throw java::IllegalArgumentException(java::String("invalid header name: \"") + name + "\"");
    }
    if ( !isHeaderValue(value) ) {
        throw java::IllegalArgumentException(java::String("invalid header value: \"") + value + "\"");
    }
    headers += name;
    headers += ": ";
    headers += value;
    headers += "\r\n";
    return *this;
}

HttpRequest &
HttpRequest::method(const java::String &name, const java::String &bodyText) {
    if ( name.isEmpty() ) {
        throw java::IllegalArgumentException("illegal method <empty string>");
    }
    if ( !isToken(name) ) {
        throw java::IllegalArgumentException(java::String("illegal method \"") + name + "\"");
    }
    verb = name;
    body = bodyText;
    return *this;
}

}
}
}
