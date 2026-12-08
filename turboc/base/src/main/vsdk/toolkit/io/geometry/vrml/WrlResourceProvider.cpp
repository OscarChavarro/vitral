#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlResourceProvider.h"

WrlResourceProvider::~WrlResourceProvider()
{
}

Image *
WrlResourceProvider::readImage(const String &)
{
    return NULL;
}

static BOOLEAN
hasScheme(const String &url)
{
    for ( int i = 0; i < url.length(); i++ ) {
        char c = url.charAt(i);
        if ( c == ':' ) {
            return i > 1;
        }
        BOOLEAN letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        BOOLEAN other = i > 0 && ((c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.');
        if ( !letter && !other ) {
            return FALSE;
        }
    }
    return FALSE;
}


String
WrlResourceProvider::resolve(const String &url, const String &baseUrl)
{
    int hash = url.indexOf('#');
    String path = hash >= 0 ? url.substring(0, hash) : url;
    if ( path.isEmpty() ) {
        return baseUrl;
    }
    if ( hasScheme(path) || path.charAt(0) == '/' ) {
        return path;
    }
    int slash = -1;
    for ( int i = 0; i < baseUrl.length(); i++ ) {
        if ( baseUrl.charAt(i) == '/' ) {
            slash = i;
        }
    }
    return slash < 0 ? path : baseUrl.substring(0, slash + 1) + path;
}

String
WrlResourceProvider::getFragment(const String &url)
{
    int hash = url.indexOf('#');
    if ( hash >= 0 ) {
        return url.substring(hash + 1);
    }
    return String();
}
