#include "vsdk/toolkit/common/VSDK.h"
#include "jackson/databind/ObjectWriter.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"

String
JsonWriter::toString(const JsonNode &node)
{
    return ObjectWriter().writeValueAsString(node);
}

BOOLEAN
JsonWriter::isUtf8Text(const char *textRef, int length)
{
    int i = 0;
    while ( i < length ) {
        const int count = textRef[i] == '\0' ? 0 : ObjectWriter::utf8Length(textRef + i, length - i);
        if ( count == 0 ) {
            return FALSE;
        }
        i += count;
    }
    return TRUE;
}
