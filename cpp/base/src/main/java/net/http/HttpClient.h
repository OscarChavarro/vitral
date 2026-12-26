#ifndef __JAVA_HTTP_CLIENT__
#define __JAVA_HTTP_CLIENT__

#include "java/net/http/HttpRequest.h"
#include "java/net/http/HttpResponse.h"
#include "java/util/concurrent/CompletionStage.h"

namespace java {
namespace net {
namespace http {

/**
Emulation of `java.net.http.HttpClient` over `java::net::Socket`: sends requests
with HTTP/1.1, each one in its own connection. As in Java, a redirection is not
followed.

C++ port note: there is no TLS, so only the `http` addresses can be used.
*/
class HttpClient {
  public:
    /**
    Emulation of `java.net.http.HttpClient.Builder`.
    */
    class Builder {
      public:
        HttpClient build() const { return HttpClient(); }
    };

    static HttpClient newHttpClient() { return HttpClient(); }
    static Builder newBuilder() { return Builder(); }

    /**
    Sends the request and waits for the answer.
    @throws IllegalArgumentException when the address is not an `http` one
    @throws ConnectException when there is no connection with the server
    @throws IOException when the answer is not complete or is not HTTP
    */
    HttpResponse
    send(const HttpRequest &request) const;

    /**
    As `send`, in another thread (without POSIX threads, before it returns). The
    stage fails when `send` would throw an exception.
    */
    java::CompletionStage<HttpResponse>
    sendAsync(const HttpRequest &request) const;
};

}
}
}

#endif
