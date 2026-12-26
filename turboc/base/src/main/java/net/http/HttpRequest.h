#ifndef __HTTP_REQUEST__
#define __HTTP_REQUEST__

#include "java/lang/String.h"

/**
Emulation of `java.net.http.HttpRequest`: what an `HttpClient` asks a server.
*/
class HttpRequest {
  private:
    String url;
    String verb;
    // Lines of the header, each one ended by "\r\n"
    String headers;
    String body;

  public:
    /**
    A `GET` of an address `http://host[:port][/path]`.
    */
    explicit HttpRequest(const String &url) : url(url), verb("GET"), headers(), body() {}

    /**
    Adds a header.
    @throws IllegalArgumentException when it has a line break
    */
    HttpRequest &
    header(const String &name, const String &value);

    /**
    Changes the method of the request, i.e. to `POST`, with the text to send.
    @throws IllegalArgumentException when the name has blanks or is empty
    */
    HttpRequest &
    method(const String &name, const String &bodyText);

    const String &uri() const { return url; }
    const String &method() const { return verb; }
    const String &getHeaders() const { return headers; }
    const String &getBody() const { return body; }
};

#endif
