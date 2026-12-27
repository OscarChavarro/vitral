#include "java/io/ByteArrayOutputStream.h"
#include "java/io/EOFException.h"
#include "java/io/UTFDataFormatException.h"
#include "java/io/_ModifiedUtf8.h"
#include "java/lang/StringBuilder.h"

namespace java {

unsigned int
_ModifiedUtf8::nextCode(const unsigned char **bytesRef) {
    /// BORROW: characters of the text; valid in this function; never deleted here.
    const unsigned char *nextRef = *bytesRef;
    unsigned int code = *nextRef++;
    const int extra = code >= 0xF0 && code < 0xF8 ? 3 : (code >= 0xE0 && code < 0xF0 ? 2 : (code >= 0xC0 && code < 0xE0 ? 1 : 0));
    int count = 0;
    // Stops at the end of the text, whose byte 0 is not a continuation
    while ( count < extra && (nextRef[count] & 0xC0) == 0x80 ) {
        count++;
    }
    if ( extra > 0 && count == extra ) {
        code &= 0x3FU >> extra;
        for ( int i = 0; i < extra; i++ ) {
            code = (code << 6) | (*nextRef++ & 0x3FU);
        }
    }
    *bytesRef = nextRef;
    return code;
}

static int
unitLength(unsigned int unit) {
    return unit >= 0x01 && unit <= 0x7F ? 1 : (unit <= 0x7FF ? 2 : 3);
}

static void
writeUnit(unsigned int unit, OutputStream *outputRef) {
    const int length = unitLength(unit);
    if ( length == 1 ) {
        outputRef->write(static_cast<int>(unit));
    } else if ( length == 2 ) {
        outputRef->write(static_cast<int>(0xC0 | (unit >> 6)));
        outputRef->write(static_cast<int>(0x80 | (unit & 0x3F)));
    } else {
        outputRef->write(static_cast<int>(0xE0 | (unit >> 12)));
        outputRef->write(static_cast<int>(0x80 | ((unit >> 6) & 0x3F)));
        outputRef->write(static_cast<int>(0x80 | (unit & 0x3F)));
    }
}

long long
_ModifiedUtf8::encodedLength(const String &text) {
    /// BORROW: characters of the text; valid in this function; never deleted here.
    const unsigned char *nextRef = reinterpret_cast<const unsigned char *>(text.c_str());
    long long length = 0;
    while ( *nextRef != 0 ) {
        const unsigned int code = nextCode(&nextRef);
        length += code >= 0x10000 ? 6 : unitLength(code);
    }
    return length;
}

void
_ModifiedUtf8::encode(const String &text, OutputStream *outputRef) {
    /// BORROW: characters of the text; valid in this function; never deleted here.
    const unsigned char *nextRef = reinterpret_cast<const unsigned char *>(text.c_str());
    while ( *nextRef != 0 ) {
        const unsigned int code = nextCode(&nextRef);
        if ( code >= 0x10000 ) {
            writeUnit(0xD800 + ((code - 0x10000) >> 10), outputRef);
            writeUnit(0xDC00 + ((code - 0x10000) & 0x3FF), outputRef);
        } else {
            writeUnit(code, outputRef);
        }
    }
}

static UTFDataFormatException
malformed(int position) {
    return UTFDataFormatException(String("malformed input around byte ") + String::valueOf(position));
}

String
_ModifiedUtf8::decode(const unsigned char *bytesRef, int length) {
    StringBuilder text;
    unsigned int high = 0; // First half of a surrogate pair, or 0
    int i = 0;
    while ( i < length ) {
        const unsigned int first = bytesRef[i];
        const int size = first < 0x80 ? 1 : ((first & 0xE0) == 0xC0 ? 2 : ((first & 0xF0) == 0xE0 ? 3 : 0));
        if ( size == 0 ) {
            throw malformed(i);
        }
        if ( size > length - i ) {
            throw UTFDataFormatException("malformed input: partial character at end");
        }
        unsigned int unit = size == 1 ? first : (size == 2 ? first & 0x1F : first & 0x0F);
        for ( int k = 1; k < size; k++ ) {
            if ( (bytesRef[i + k] & 0xC0) != 0x80 ) {
                throw malformed(i + 2);
            }
            unit = (unit << 6) | (bytesRef[i + k] & 0x3FU);
        }
        i += size;
        if ( high != 0 && unit >= 0xDC00 && unit < 0xE000 ) {
            const unsigned int code = 0x10000 + ((high - 0xD800) << 10) + (unit - 0xDC00);
            text.append(static_cast<char>(0xF0 | (code >> 18)));
            text.append(static_cast<char>(0x80 | ((code >> 12) & 0x3F)));
            text.append(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
            text.append(static_cast<char>(0x80 | (code & 0x3F)));
            high = 0;
            continue;
        }
        for ( int pass = 0; pass < 2; pass++ ) {
            // First the half that had no pair, if any
            const unsigned int value = pass == 0 ? high : unit;
            if ( pass == 0 && high == 0 ) {
                continue;
            }
            if ( pass == 1 && unit >= 0xD800 && unit < 0xDC00 ) {
                high = unit;
                continue;
            }
            if ( value >= 0x01 && value <= 0x7F ) {
                text.append(static_cast<char>(value));
            } else if ( value <= 0x7FF ) {
                text.append(static_cast<char>(0xC0 | (value >> 6)));
                text.append(static_cast<char>(0x80 | (value & 0x3F)));
            } else {
                text.append(static_cast<char>(0xE0 | (value >> 12)));
                text.append(static_cast<char>(0x80 | ((value >> 6) & 0x3F)));
                text.append(static_cast<char>(0x80 | (value & 0x3F)));
            }
            if ( pass == 0 ) {
                high = 0;
            }
        }
    }
    if ( high != 0 ) {
        text.append(static_cast<char>(0xE0 | (high >> 12)));
        text.append(static_cast<char>(0x80 | ((high >> 6) & 0x3F)));
        text.append(static_cast<char>(0x80 | (high & 0x3F)));
    }
    return text.toString();
}

/**
@return the bytes before the character that the end of the stream cut, if any
*/
static int
lengthOfWhole(const unsigned char *bytesRef, int length) {
    if ( length >= 2 && (bytesRef[length - 2] & 0xF0) == 0xE0 ) {
        return length - 2;
    }
    if ( length >= 1 && ((bytesRef[length - 1] & 0xF0) == 0xE0 || (bytesRef[length - 1] & 0xE0) == 0xC0) ) {
        return length - 1;
    }
    return length;
}

String
_ModifiedUtf8::read(InputStream *inputRef, long long length) {
    // In parts, so that a wrong length ends the stream before taking its memory
    ByteArrayOutputStream bytes;
    unsigned char part[1024];
    while ( bytes.size() < length ) {
        const long long rest = length - bytes.size();
        const int size = rest < static_cast<long long>(sizeof(part)) ? static_cast<int>(rest) : static_cast<int>(sizeof(part));
        try {
            const int count = inputRef->read(part, 0, size);
            if ( count < 0 ) {
                throw EOFException();
            }
            bytes.write(part, 0, count);
        }
        catch ( const IOException & ) {
            // A wrong character found before is the first problem
            decode(bytes.toByteArray(), lengthOfWhole(bytes.toByteArray(), bytes.size()));
            throw;
        }
    }
    return decode(bytes.toByteArray(), bytes.size());
}

}
