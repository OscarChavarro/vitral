#ifndef __MCP_SESSION_TABLE__
#define __MCP_SESSION_TABLE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/io/network/mcp/McpSession.h"

/**
The open sessions of the HTTP transport by their identifiers, for several
threads. When there are too many, the one that was not used for the longest
time ends: its client is told to start another one.
*/
class McpSessionTable {
private:
    java::ReentrantLock lock;
    // From the least to the most recently used
    java::ArrayList<java::String> identifiers;
    java::ArrayList<McpSession> sessions;
    long maximumSize;

    McpSessionTable(const McpSessionTable &);
    McpSessionTable &operator=(const McpSessionTable &);

public:
    explicit McpSessionTable(long maximumSize);

    /**
    @return the identifier of the new session, that can not be guessed
    @throws IllegalStateException if the system has no random numbers
    */
    java::String add(const McpSession &session);

    /**
    @param session gets the state of the session
    @return false if there is no such session
    */
    bool find(const java::String &identifier, McpSession &session);

    /// @return false if there was no such session
    bool remove(const java::String &identifier);

    void clear();
};

#endif
