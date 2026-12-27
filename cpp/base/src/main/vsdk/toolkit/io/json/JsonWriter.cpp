#include "jackson/databind/ObjectWriter.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"

java::String
JsonWriter::toString(const jackson::databind::JsonNode &node)
{
    return jackson::databind::ObjectWriter().writeValueAsString(node);
}

bool
JsonWriter::isUtf8Text(const char *textRef, int length)
{
    int i = 0;
    while ( i < length ) {
        const int count = textRef[i] == '\0' ? 0 : jackson::databind::ObjectWriter::utf8Length(textRef + i, length - i);
        if ( count == 0 ) {
            return false;
        }
        i += count;
    }
    return true;
}
