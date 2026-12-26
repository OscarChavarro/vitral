#ifndef __JAVA_HTTP_RESPONSE__
#define __JAVA_HTTP_RESPONSE__

#include "java/lang/String.h"

namespace java {
namespace net {
namespace http {

/**
Emulation of `java.net.http.HttpResponse<String>`: the answer of a server, whose
body is a text.
*/
class HttpResponse {
  private:
    int status;
    // Lines of the header, each one ended by "\r\n"
    java::String headers;
    java::String text;

  public:
    HttpResponse() : status(0), headers(), text() {}
    HttpResponse(int status, const java::String &headers, const java::String &text) :
        status(status), headers(headers), text(text) {}

    int statusCode() const { return status; }
    const java::String &body() const { return text; }

    /**
    @param name name of a header, in any case
    @return its first value, or an empty text when the answer does not have it
    */
    java::String
    firstHeaderValue(const java::String &name) const;
};

}
}
}

#endif
