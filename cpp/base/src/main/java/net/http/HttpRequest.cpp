#include "java/lang/IllegalArgumentException.h"
#include "java/net/http/HttpRequest.h"

namespace java {
namespace net {
namespace http {

HttpRequest &
HttpRequest::header(const java::String &name, const java::String &value) {
    // A line break would let the value add other headers
    if ( name.isEmpty() || name.indexOf(':') >= 0 || name.indexOf('\n') >= 0 || name.indexOf('\r') >= 0 ) {
        throw java::IllegalArgumentException(java::String("invalid header name: \"") + name + "\"");
    }
    if ( value.indexOf('\n') >= 0 || value.indexOf('\r') >= 0 ) {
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
    if ( name.isEmpty() || name.indexOf(' ') >= 0 || name.indexOf('\n') >= 0 || name.indexOf('\r') >= 0 ) {
        throw java::IllegalArgumentException(java::String("illegal method \"") + name + "\"");
    }
    verb = name;
    body = bodyText;
    return *this;
}

}
}
}
