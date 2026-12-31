#ifndef __JAVA_HTTP_REQUEST__
#define __JAVA_HTTP_REQUEST__

#include "java/lang/String.h"

namespace java {
namespace net {
namespace http {

/**
Emulation of `java.net.http.HttpRequest`: what an `HttpClient` asks a server.
*/
class HttpRequest {
  private:
    java::String url;
    java::String verb;
    // Lines of the header, each one ended by "\r\n"
    java::String headers;
    java::String body;

  public:
    /**
    A `GET` of an address `http://host[:port][/path]`.
    */
    explicit HttpRequest(const java::String &url) : url(url), verb("GET"), headers(), body() {}

    /**
    Adds a header.
    @throws IllegalArgumentException when the name has a character that is not
    of a name, or the value a line break or another control character
    */
    HttpRequest &
    header(const java::String &name, const java::String &value);

    /**
    Changes the method of the request, i.e. to `POST`, with the text to send.
    @throws IllegalArgumentException when the name is empty or has a
    character that is not of a name
    */
    HttpRequest &
    method(const java::String &name, const java::String &bodyText);

    const java::String &uri() const { return url; }
    const java::String &method() const { return verb; }
    const java::String &getHeaders() const { return headers; }
    const java::String &getBody() const { return body; }
};

}
}
}

#endif
