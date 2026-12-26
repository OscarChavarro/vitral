#ifndef __BASE64__
#define __BASE64__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

namespace java {

/**
Emulation of `java.util.Base64`, with the basic alphabet of RFC 4648 and
padding.

C++ port note: there are no encoder and decoder objects: the methods of
`Base64.getEncoder()` and `Base64.getDecoder()` are static here.
*/
class Base64 {
  public:
    /**
    As Java `Base64.getEncoder().encodeToString`.
    */
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    static String encodeToString(const unsigned char *bytesRef, int length);

    /**
    As Java `Base64.getDecoder().decode`.
    @throws IllegalArgumentException if the text is not in Base64
    */
    static ArrayList<unsigned char> decode(const String &text);
};

}

#endif
