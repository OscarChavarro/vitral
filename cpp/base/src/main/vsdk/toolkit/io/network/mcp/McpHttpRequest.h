#ifndef __MCP_HTTP_REQUEST__
#define __MCP_HTTP_REQUEST__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/**
A request of HTTP/1.1. The names of the headers are kept in lower case, as
they are compared without case.
*/
class McpHttpRequest {
private:
    java::String method;
    java::String target;
    bool http10;
    java::ArrayList<java::String> headerNames;
    java::ArrayList<java::String> headerValues;
    java::String body;

public:
    McpHttpRequest() : http10(false) {}

    void clear();
    void setRequestLine(const java::String &method, const java::String &target, bool isHttp10);
    void addHeader(const java::String &lowerCaseName, const java::String &value);
    void setBody(const java::String &text) { body = text; }

    const java::String &getMethod() const { return method; }

    /// @return the target without its query
    java::String getPath() const;

    const java::String &getBody() const { return body; }

    /// @return how many times a header is in the request
    /// BORROW: `lowerCaseNameRef`: valid during the call; never deleted here.
    int countHeader(const char *lowerCaseNameRef) const;

    /// @return the value of the first header with the name, or an empty text
    /// BORROW: `lowerCaseNameRef`: valid during the call; never deleted here.
    java::String getHeader(const char *lowerCaseNameRef) const;

    /// @return true if the header is a list with that token, as "close" in
    /// `Connection`
    /// BORROW: `lowerCaseNameRef`, `lowerCaseTokenRef`: valid during the call; never deleted here.
    bool hasToken(const char *lowerCaseNameRef, const char *lowerCaseTokenRef) const;

    bool hasBody() const;

    /// @return true if the connection ends after the answer
    bool isLast() const;
};

#endif
