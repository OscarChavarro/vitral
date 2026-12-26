#ifndef __BASE64__
#define __BASE64__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/**
Emulation of `java.util.Base64`, with the basic alphabet of RFC 4648 and
padding.
*/
class Base64 {
  private:
    // No objects: declared and not defined
    Base64();

  public:
    /**
    Emulation of `java.util.Base64.Encoder`.
    */
    class Encoder {
      public:
        /// BORROW: `bytesRef`: valid during the call; never deleted here.
        String encodeToString(const unsigned char *bytesRef, int length) const;
    };

    /**
    Emulation of `java.util.Base64.Decoder`.
    */
    class Decoder {
      public:
        /**
        As in Java, the padding may be absent, but not incomplete.
        @throws IllegalArgumentException if the text is not in Base64
        */
        ArrayList<unsigned char> decode(const String &text) const;
    };

    static Encoder getEncoder() { return Encoder(); }
    static Decoder getDecoder() { return Decoder(); }
};

#endif
