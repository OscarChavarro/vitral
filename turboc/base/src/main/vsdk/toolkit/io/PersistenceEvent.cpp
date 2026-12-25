#include <stdio.h>

#include "vsdk/toolkit/io/PersistenceEvent.h"

/// BORROW: string constants; never deleted.
static const char *OPERATION_NAMES[] = {
    "READ", "WRITE", "SEEK", "SKIP", "LABEL_START", "LABEL_END", "CLOSE", "ERROR"
};

/// BORROW: string constants; never deleted.
static const char *DATA_TYPE_NAMES[] = {
    "INT8", "UINT8", "INT16", "UINT16", "INT32", "UINT32", "INT64", "FLOAT32", "FLOAT64",
    "BOOLEAN", "BYTES", "FIXED_ASCII_STRING", "ASCII_STRING", "UTF8_STRING", "ASCII_LINE",
    "UTF8_LINE", "ASCII_TOKEN", "NONE"
};

/// BORROW: string constants; never deleted.
static const char *BYTE_ORDER_NAMES[] = {
    "LITTLE_ENDIAN", "BIG_ENDIAN", "NOT_APPLICABLE"
};

PersistenceEvent::PersistenceEvent():
    sequence(0), operation(PERSISTENCE_OP_READ), dataType(PERSISTENCE_NONE),
    byteOrder(PERSISTENCE_NOT_APPLICABLE), offset(0), length(0), targetOffset(-1), valuePresent(FALSE),
    labelId(-1), parentLabelId(-1), errorPresent(FALSE)
{
}

const char *
PersistenceEvent::operationName(PersistenceOperation operation)
{
    return OPERATION_NAMES[operation];
}

const char *
PersistenceEvent::dataTypeName(PersistenceDataType dataType)
{
    return DATA_TYPE_NAMES[dataType];
}

const char *
PersistenceEvent::byteOrderName(PersistenceByteOrder byteOrder)
{
    return BYTE_ORDER_NAMES[byteOrder];
}

static void
appendText(String &json, const String &text)
{
    char escape[8];
    int i;

    json += "\"";
    for ( i = 0; i < text.length(); i++ ) {
        char c = text.charAt(i);
        if ( c == '"' ) {
            json += "\\\"";
        }
        else if ( c == '\\' ) {
            json += "\\\\";
        }
        else if ( c == '\n' ) {
            json += "\\n";
        }
        else if ( c == '\r' ) {
            json += "\\r";
        }
        else if ( c == '\t' ) {
            json += "\\t";
        }
        else if ( (unsigned char)c < 0x20 ) {
            sprintf(escape, "\\u%04x", (unsigned int)(unsigned char)c);
            json += escape;
        }
        else {
            escape[0] = c;
            escape[1] = '\0';
            json += escape;
        }
    }
    json += "\"";
}

String
PersistenceEvent::toJson() const
{
    String json("{\"sequence\":");

    json += String::valueOf(sequence);
    json += ",\"operation\":\"";
    json += operationName(operation);
    json += "\",\"dataType\":\"";
    json += dataTypeName(dataType);
    json += "\",\"byteOrder\":\"";
    json += byteOrderName(byteOrder);
    json += "\",\"offset\":";
    json += String::valueOf(offset);
    json += ",\"length\":";
    json += String::valueOf(length);
    if ( operation == PERSISTENCE_OP_SEEK ) {
        json += ",\"targetOffset\":";
        json += String::valueOf(targetOffset);
    }
    if ( valuePresent ) {
        json += ",\"value\":";
        appendText(json, value);
    }
    json += ",\"labelId\":";
    json += String::valueOf(labelId);
    json += ",\"parentLabelId\":";
    json += String::valueOf(parentLabelId);
    if ( operation == PERSISTENCE_OP_LABEL_START || operation == PERSISTENCE_OP_LABEL_END ) {
        json += ",\"labelType\":";
        appendText(json, labelType);
        json += ",\"labelName\":";
        appendText(json, labelName);
    }
    if ( errorPresent ) {
        json += ",\"error\":";
        appendText(json, error);
    }
    json += "}";
    return json;
}
