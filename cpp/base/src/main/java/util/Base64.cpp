#include <cstring>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "java/util/Base64.h"

namespace java {

namespace {

const char ALPHABET[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/// @return the 6 bits of a character
unsigned int bitsOf(char c)
{
    /// BORROW: place in `ALPHABET`; valid in this function; never deleted here.
    const char *placeRef = c == '\0' ? nullptr : std::strchr(ALPHABET, c);
    if ( placeRef == nullptr ) {
        throw IllegalArgumentException("Illegal base64 character");
    }
    return static_cast<unsigned int>(placeRef - ALPHABET);
}

}

String
Base64::Encoder::encodeToString(const unsigned char *bytesRef, int length) const
{
    StringBuilder text;
    for ( int i = 0; i < length; i += 3 ) {
        const int count = length - i < 3 ? length - i : 3;
        unsigned int bits = 0;
        for ( int j = 0; j < 3; j++ ) {
            bits = (bits << 8) | (j < count ? bytesRef[i + j] : 0u);
        }
        text.append(ALPHABET[(bits >> 18) & 63]);
        text.append(ALPHABET[(bits >> 12) & 63]);
        text.append(count > 1 ? ALPHABET[(bits >> 6) & 63] : '=');
        text.append(count > 2 ? ALPHABET[bits & 63] : '=');
    }
    return text.toString();
}

ArrayList<unsigned char>
Base64::Decoder::decode(const String &text) const
{
    ArrayList<unsigned char> bytes;
    int length = text.length();
    while ( length > 0 && text.length() - length < 2 && text.charAt(length - 1) == '=' ) {
        length--;
    }
    // As Java, the padding may be absent, but not incomplete
    if ( length % 4 == 1 || (length < text.length() && text.length() % 4 != 0) ) {
        throw IllegalArgumentException("Wrong length of a base64 text");
    }
    unsigned int bits = 0;
    int bitCount = 0;
    for ( int i = 0; i < length; i++ ) {
        bits = (bits << 6) | bitsOf(text.charAt(i));
        bitCount += 6;
        if ( bitCount >= 8 ) {
            bitCount -= 8;
            bytes.add(static_cast<unsigned char>((bits >> bitCount) & 0xFF));
        }
    }
    return bytes;
}

}
