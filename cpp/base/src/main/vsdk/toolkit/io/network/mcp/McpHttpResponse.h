#ifndef __MCP_HTTP_RESPONSE__
#define __MCP_HTTP_RESPONSE__

#include "java/lang/String.h"

/**
An answer of HTTP/1.1, with a JSON body or without one. It is used by value.
*/
class McpHttpResponse {
private:
    int status;
    java::String body;
    // Lines of more headers, each one with its end of line
    java::String moreHeaders;

    static java::String reasonOf(int status);

public:
    explicit McpHttpResponse(int status, const java::String &jsonBody = "");

    /// An error with a JSON-RPC message without identifier
    static McpHttpResponse error(int status, const java::String &message);

    /**
    @param value text without control characters
    */
    McpHttpResponse &addHeader(const java::String &name, const java::String &value);

    int getStatus() const { return status; }
    const java::String &getBody() const { return body; }

    /**
    @param isLast true if the connection ends after this answer
    @param withBody false for the answer to a HEAD, that only says its length
    @return the bytes of the answer
    */
    java::String toHttp(bool isLast, bool withBody) const;
};

#endif
