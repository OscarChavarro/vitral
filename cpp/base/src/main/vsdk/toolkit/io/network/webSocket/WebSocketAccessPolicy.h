#ifndef __WEB_SOCKET_ACCESS_POLICY__
#define __WEB_SOCKET_ACCESS_POLICY__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/**
Who can connect to a `WebSocketServer`.

- With a key, a client gives it in the address: `ws://host:port/?key=...`.
- A browser tells the origin of the page that connects, and any page that its
  user visits can try. So a connection with an origin is accepted only when that
  origin was allowed; a program that is not a browser gives none.
*/
class WebSocketAccessPolicy {
private:
    java::String key;
    java::ArrayList<java::String> allowedOrigins;

    static java::String queryValueOf(const java::String &target, const java::String &name);
    static bool isSameSecret(const java::String &given, const java::String &expected);

public:
    WebSocketAccessPolicy();

    /// @param value the key, or an empty text for none
    void setKey(const java::String &value) { key = value; }
    bool hasKey() const { return key.length() > 0; }

    /// @param origin as a browser gives it: `http://localhost:4200`
    void allowOrigin(const java::String &origin);

    /**
    @param target what the client asks for: the path and the query
    @param origin the one that the client gives, or an empty text
    */
    bool accepts(const java::String &target, const java::String &origin) const;
};

#endif
