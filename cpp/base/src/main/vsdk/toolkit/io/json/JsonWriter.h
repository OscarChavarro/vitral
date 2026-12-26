#ifndef __JSON_WRITER__
#define __JSON_WRITER__

#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "jackson/databind/JsonNode.h"

/**
Writes a tree of `JsonNode` as JSON text (RFC 8259), in one line and without
blanks, as Jackson's `ObjectMapper.writeValueAsString`.

- A double is written with the fewest digits that read back as the same
  number. NaN and the infinities, that JSON does not have, are written as
  null; so is the missing node.
- The text is always valid UTF-8: each wrong byte of a string is replaced by
  U+FFFD.
- The numbers have a decimal point in any locale of the C library.
*/
class JsonWriter {
private:
    static void appendNode(java::StringBuilder &out, const jackson::databind::JsonNode &node);
    static void appendString(java::StringBuilder &out, const java::String &text);
    static void appendDouble(java::StringBuilder &out, double value);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    static int utf8Length(const char *textRef, int available);

public:
    static java::String toString(const jackson::databind::JsonNode &node);

    /**
    @return true if the bytes are UTF-8 text, without null characters
    */
    /// BORROW: `textRef`: valid during the call; never deleted here.
    static bool isUtf8Text(const char *textRef, int length);
};

#endif
