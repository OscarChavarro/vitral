#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/json/JsonWriter.h"
#include "vsdk/toolkit/io/network/mcp/McpHttpResponse.h"
#include "vsdk/toolkit/io/network/mcp/McpProtocol.h"

McpHttpResponse::McpHttpResponse(int status, const java::String &jsonBody)
    : status(status), body(jsonBody)
{
}

McpHttpResponse
McpHttpResponse::error(int status, const java::String &message)
{
    return McpHttpResponse(status, JsonWriter::toString(McpProtocol::errorMessage(
        jackson::databind::JsonNode::missingNode(), McpProtocol::INVALID_REQUEST, message)));
}

McpHttpResponse &
McpHttpResponse::addHeader(const java::String &name, const java::String &value)
{
    moreHeaders += name + ": " + value + "\r\n";
    return *this;
}

java::String
McpHttpResponse::reasonOf(int status)
{
    switch ( status ) {
      case 200: return "OK";
      case 202: return "Accepted";
      case 400: return "Bad Request";
      case 403: return "Forbidden";
      case 404: return "Not Found";
      case 405: return "Method Not Allowed";
      case 406: return "Not Acceptable";
      case 408: return "Request Timeout";
      case 411: return "Length Required";
      case 413: return "Content Too Large";
      case 415: return "Unsupported Media Type";
      case 417: return "Expectation Failed";
      case 431: return "Request Header Fields Too Large";
      case 501: return "Not Implemented";
      case 503: return "Service Unavailable";
      case 505: return "HTTP Version Not Supported";
      default: return "Internal Server Error";
    }
}

java::String
McpHttpResponse::toHttp(bool isLast, bool withBody) const
{
    java::StringBuilder text;
    text.append("HTTP/1.1 ").append(status).append(' ').append(reasonOf(status)).append("\r\n");
    if ( !body.isEmpty() ) {
        text.append("Content-Type: application/json\r\n");
    }
    text.append("Content-Length: ").append(body.length()).append("\r\n");
    text.append("Cache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\n");
    text.append(moreHeaders);
    text.append(isLast ? "Connection: close\r\n\r\n" : "Connection: keep-alive\r\n\r\n");
    if ( withBody ) {
        text.append(body);
    }
    return text.toString();
}
