#include <cstdio>

#include "java/security/SecureRandom.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/network/mcp/McpSessionTable.h"

McpSessionTable::McpSessionTable(long maximumSize) : maximumSize(maximumSize)
{
}

java::String
McpSessionTable::add(const McpSession &session)
{
    const int LENGTH = 16;
    unsigned char bytes[LENGTH];
    java::SecureRandom random;
    random.nextBytes(bytes, LENGTH);
    char identifier[2 * LENGTH + 1];
    for ( int i = 0; i < LENGTH; i++ ) {
        std::snprintf(identifier + 2 * i, 3, "%02x", static_cast<unsigned int>(bytes[i]));
    }

    lock.lock();
    if ( identifiers.size() >= maximumSize ) {
        identifiers.remove(0L);
        sessions.remove(0L);
    }
    identifiers.add(identifier);
    sessions.add(session);
    lock.unlock();
    return identifier;
}

bool
McpSessionTable::find(const java::String &identifier, McpSession &session)
{
    lock.lock();
    const long index = identifiers.indexOf(identifier);
    if ( index >= 0 ) {
        session = sessions.get(index);
        identifiers.remove(index);
        sessions.remove(index);
        identifiers.add(identifier);
        sessions.add(session);
    }
    lock.unlock();
    return index >= 0;
}

bool
McpSessionTable::remove(const java::String &identifier)
{
    lock.lock();
    const long index = identifiers.indexOf(identifier);
    if ( index >= 0 ) {
        identifiers.remove(index);
        sessions.remove(index);
    }
    lock.unlock();
    return index >= 0;
}

void
McpSessionTable::clear()
{
    lock.lock();
    identifiers.clear();
    sessions.clear();
    lock.unlock();
}
