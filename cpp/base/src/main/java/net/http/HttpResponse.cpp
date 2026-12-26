#include "java/net/http/HttpResponse.h"

namespace java {
namespace net {
namespace http {

java::String
HttpResponse::firstHeaderValue(const java::String &name) const {
    int start = 0;
    while ( start < headers.length() ) {
        int end = headers.indexOf('\n', start);
        if ( end < 0 ) {
            end = headers.length();
        }
        const java::String line = headers.substring(start, end);
        const int colon = line.indexOf(':');
        if ( colon > 0 && line.substring(0, colon).equalsIgnoreCase(name) ) {
            return line.substring(colon + 1).trim();
        }
        start = end + 1;
    }
    return java::String();
}

}
}
}
