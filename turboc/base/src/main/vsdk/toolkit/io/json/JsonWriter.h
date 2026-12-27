#ifndef __JSON_WRITER__
#define __JSON_WRITER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "jackson/databind/JsonNode.h"

/**
Short name of Jackson's `ObjectWriter`, which has the format of the text
*/
class JsonWriter {
public:
    static String toString(const JsonNode &node);

    /**
    @return true if the bytes are UTF-8 text, without null characters
    */
    /// BORROW: `textRef`: valid during the call; never deleted here.
    static BOOLEAN isUtf8Text(const char *textRef, int length);
};

#endif
