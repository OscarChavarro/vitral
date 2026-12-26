#ifndef __MCP_SESSION__
#define __MCP_SESSION__

#include "java/lang/String.h"

/**
The state of a client of a revision with handshake: the revision agreed in
`initialize`, or an empty text before it. It is used by value.
*/
class McpSession {
private:
    java::String protocolVersion;

public:
    McpSession() {}

    bool isInitialized() const { return !protocolVersion.isEmpty(); }
    const java::String &getProtocolVersion() const { return protocolVersion; }
    void setProtocolVersion(const java::String &version) { protocolVersion = version; }
};

#endif
