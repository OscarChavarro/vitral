#ifndef __JAVA_MODIFIED_UTF8__
#define __JAVA_MODIFIED_UTF8__

#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"

namespace java {

/**
The modified UTF-8 of `java.io.DataInput`: each UTF-16 unit is encoded alone, so
a character above U+FFFF takes six bytes, and the character 0 takes two.

As in `String::hashCode`, a byte of a `String` that is not UTF-8 counts as one
unit. The character 0, that a `String` can not have, is kept in it as the bytes
C0 80.
*/
class _ModifiedUtf8 {
  public:
    /**
    Takes the next character of a text in UTF-8.
    @return its code
    */
    /// BORROW: `bytesRef`: position in the text, moved after the character; never deleted here.
    static unsigned int
    nextCode(const unsigned char **bytesRef);

    static long long
    encodedLength(const String &text);

    /// BORROW: `outputRef`: valid during the call; never deleted here.
    static void
    encode(const String &text, OutputStream *outputRef);

    /**
    @throws UTFDataFormatException as `java.io.DataInputStream.readUTF`
    */
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    static String
    decode(const unsigned char *bytesRef, int length);

    /**
    Reads a text from the stream and decodes it.
    @throws EOFException when the stream ends before
    @throws UTFDataFormatException when what could be read is wrong, also if the
    stream ends before
    */
    /// BORROW: `inputRef`: valid during the call; never deleted here.
    static String
    read(InputStream *inputRef, long long length);
};

}

#endif
