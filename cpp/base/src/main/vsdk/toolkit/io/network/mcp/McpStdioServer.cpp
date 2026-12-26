#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/json/JsonWriter.h"
#include "vsdk/toolkit/io/network/mcp/McpStdioServer.h"

const int McpStdioServer::DEFAULT_MAXIMUM_MESSAGE_SIZE;

McpStdioServer::McpStdioServer(const McpDispatcher &dispatcher, java::InputStream *inputRef,
    java::OutputStream *outputRef)
    : dispatcher(dispatcher), inputRef(inputRef), outputRef(outputRef),
      maximumMessageSize(DEFAULT_MAXIMUM_MESSAGE_SIZE)
{
}

/**
@param line gets the line, without its end
@param isWrong gets true for a line that is too long or has null characters
@return false at the end of the input
*/
bool
McpStdioServer::readLine(java::String &line, bool &isWrong)
{
    java::StringBuilder text;
    isWrong = false;
    // Byte by byte: a read of a block would wait for more messages
    int c = inputRef->read();
    if ( c < 0 ) {
        return false;
    }
    while ( c >= 0 && c != '\n' ) {
        if ( c == 0 || text.length() >= maximumMessageSize ) {
            isWrong = true;
        }
        if ( !isWrong ) {
            text.append(static_cast<char>(c));
        }
        c = inputRef->read();
    }
    line = text.toString();
    return true;
}

void
McpStdioServer::run()
{
    McpSession session;
    java::String line;
    bool isWrong;
    while ( readLine(line, isWrong) ) {
        if ( !isWrong && line.trim().isEmpty() ) {
            continue;
        }
        const McpReply reply = dispatcher.dispatch(isWrong ? java::String("") : line, session);
        if ( !reply.hasMessage() ) {
            continue;
        }
        const java::String answer = JsonWriter::toString(reply.getMessage()) + "\n";
        outputRef->write(reinterpret_cast<const unsigned char *>(answer.c_str()), 0, answer.length());
        outputRef->flush();
    }
}
