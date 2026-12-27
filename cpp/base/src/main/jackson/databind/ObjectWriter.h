#ifndef __JACKSON_OBJECT_WRITER__
#define __JACKSON_OBJECT_WRITER__

#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "jackson/databind/JsonNode.h"

namespace jackson {
namespace databind {

/**
Writes a tree of `JsonNode` as JSON text (RFC 8259), in one line and without
blanks, as Jackson's `ObjectWriter.writeValueAsString`.

- A double is written with the fewest digits that read back as the same
  number. NaN and the infinities, that JSON does not have, are written as
  null; so is the missing node.
- The text is always valid UTF-8: each wrong byte of a string is replaced by
  U+FFFD.
- The numbers have a decimal point in any locale of the C library.
*/
class ObjectWriter {
private:
    static void appendNode(java::StringBuilder &out, const JsonNode &node);
    static void appendString(java::StringBuilder &out, const java::String &text);
    static void appendDouble(java::StringBuilder &out, double value);

public:
    java::String
    writeValueAsString(const JsonNode &value) const;

    /**
    @return the bytes of the character at the start of the text, or 0 if they
    are not UTF-8 (RFC 3629)
    */
    /// BORROW: `textRef`: valid during the call; never deleted here.
    static int utf8Length(const char *textRef, int available);
};

}
}

#endif
