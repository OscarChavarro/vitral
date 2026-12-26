#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/network/mcp/McpHttpRequest.h"

void
McpHttpRequest::clear()
{
    method = "";
    target = "";
    http10 = false;
    headerNames.clear();
    headerValues.clear();
    body = "";
}

void
McpHttpRequest::setRequestLine(const java::String &method, const java::String &target, bool isHttp10)
{
    this->method = method;
    this->target = target;
    http10 = isHttp10;
}

void
McpHttpRequest::addHeader(const java::String &lowerCaseName, const java::String &value)
{
    headerNames.add(lowerCaseName);
    headerValues.add(value);
}

java::String
McpHttpRequest::getPath() const
{
    const int query = target.indexOf('?');
    return query < 0 ? target : target.substring(0, query);
}

int
McpHttpRequest::countHeader(const char *lowerCaseNameRef) const
{
    int count = 0;
    for ( long i = 0; i < headerNames.size(); i++ ) {
        if ( headerNames.get(i).equals(lowerCaseNameRef) ) {
            count++;
        }
    }
    return count;
}

java::String
McpHttpRequest::getHeader(const char *lowerCaseNameRef) const
{
    for ( long i = 0; i < headerNames.size(); i++ ) {
        if ( headerNames.get(i).equals(lowerCaseNameRef) ) {
            return headerValues.get(i);
        }
    }
    return "";
}

bool
McpHttpRequest::hasToken(const char *lowerCaseNameRef, const char *lowerCaseTokenRef) const
{
    for ( long i = 0; i < headerNames.size(); i++ ) {
        if ( !headerNames.get(i).equals(lowerCaseNameRef) ) {
            continue;
        }
        const java::String value = headerValues.get(i).toLowerCase();
        int start = 0;
        while ( start <= value.length() ) {
            int end = value.indexOf(',', start);
            if ( end < 0 ) {
                end = value.length();
            }
            java::String token = value.substring(start, end);
            const int parameters = token.indexOf(';');
            if ( parameters >= 0 ) {
                token = token.substring(0, parameters);
            }
            if ( token.trim().equals(lowerCaseTokenRef) ) {
                return true;
            }
            start = end + 1;
        }
    }
    return false;
}

bool
McpHttpRequest::hasBody() const
{
    return countHeader("transfer-encoding") > 0 ||
        (countHeader("content-length") > 0 && !getHeader("content-length").equals("0"));
}

bool
McpHttpRequest::isLast() const
{
    return hasToken("connection", "close") || (http10 && !hasToken("connection", "keep-alive"));
}
