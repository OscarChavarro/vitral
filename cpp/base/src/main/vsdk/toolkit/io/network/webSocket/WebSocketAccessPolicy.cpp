#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/network/webSocket/WebSocketAccessPolicy.h"

WebSocketAccessPolicy::WebSocketAccessPolicy()
{
}

void
WebSocketAccessPolicy::allowOrigin(const java::String &origin)
{
    allowedOrigins.add(origin);
}

java::String
WebSocketAccessPolicy::queryValueOf(const java::String &target, const java::String &name)
{
    const java::String prefix = name + "=";
    int start = target.indexOf('?') + 1;
    while ( start > 0 ) {
        const int end = target.indexOf('&', start);
        const java::String pair = end < 0 ? target.substring(start) : target.substring(start, end);
        if ( pair.startsWith(prefix.c_str()) ) {
            return pair.substring(prefix.length());
        }
        start = end + 1;
    }
    return java::String();
}

// The time does not tell how many characters are right
bool
WebSocketAccessPolicy::isSameSecret(const java::String &given, const java::String &expected)
{
    if ( given.length() != expected.length() ) {
        return false;
    }
    int difference = 0;
    for ( int i = 0; i < given.length(); i++ ) {
        difference |= given.charAt(i) ^ expected.charAt(i);
    }
    return difference == 0;
}

bool
WebSocketAccessPolicy::accepts(const java::String &target, const java::String &origin) const
{
    if ( hasKey() && !isSameSecret(queryValueOf(target, "key"), key) ) {
        return false;
    }
    if ( origin.length() == 0 ) {
        return true;
    }
    for ( long i = 0; i < allowedOrigins.size(); i++ ) {
        if ( allowedOrigins.get(i).equals(origin) ) {
            return true;
        }
    }
    return false;
}
