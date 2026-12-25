#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "java/lang/String.h"
#include "java/util/Formatter.h"
#include "java/util/_CFormatter.h"
namespace java {

void
String::assignText(const char *textRef) {
    /// BORROW: parameter `textRef`, string constant; valid in this function; never deleted here.
    const char *sourceRef = (textRef == nullptr) ? "" : textRef;
    const std::size_t textLength = std::strlen(sourceRef);
    /// OWN: handed to `value`.
    char *newValue = new char[textLength + 1];
    std::strcpy(newValue, sourceRef);
    if ( value != nullptr ) {
        delete[] value;
    }
    value = newValue;
}

String::String():
    value(nullptr)
{
    assignText("");
}

String::String(const String &other):
    value(nullptr)
{
    assignText(other.value);
}

String::String(const char *textRef):
    value(nullptr)
{
    assignText(textRef);
}

String::~String() {
    dispose();
}

void
String::dispose() {
    if ( value != nullptr ) {
        delete[] value;
        value = nullptr;
    }
}

String &
String::operator=(const String &other) {
    if ( this != &other ) {
        assignText(other.value);
    }
    return *this;
}

String &
String::operator=(const char *otherRef) {
    assignText(otherRef);
    return *this;
}

const char *
String::c_str() const {
    return value == nullptr ? "" : value;
}

int
String::length() const {
    return static_cast<int>(std::strlen(c_str()));
}

bool
String::isEmpty() const {
    return c_str()[0] == '\0';
}

char
String::charAt(int index) const {
    if ( index < 0 || index >= length() ) {
        return '\0';
    }
    return c_str()[index];
}

bool
String::equals(const String &other) const {
    return std::strcmp(c_str(), other.c_str()) == 0;
}

bool
String::equals(const char *otherRef) const {
    return std::strcmp(c_str(), otherRef == nullptr ? "" : otherRef) == 0;
}

int
String::hashCode() const {
    /// BORROW: characters of this text; valid in this function; never deleted here.
    const unsigned char *bytesRef = reinterpret_cast<const unsigned char *>(c_str());
    unsigned int hash = 0;
    while ( *bytesRef != 0 ) {
        unsigned int code = *bytesRef++;
        const int extra = code >= 0xF0 && code < 0xF8 ? 3 : (code >= 0xE0 && code < 0xF0 ? 2 : (code >= 0xC0 && code < 0xE0 ? 1 : 0));
        int count = 0;
        // Stops at the end of the text, whose byte 0 is not a continuation
        while ( count < extra && (bytesRef[count] & 0xC0) == 0x80 ) {
            count++;
        }
        if ( extra > 0 && count == extra ) {
            code &= 0x3FU >> extra;
            for ( int i = 0; i < extra; i++ ) {
                code = (code << 6) | (*bytesRef++ & 0x3FU);
            }
        }
        if ( code >= 0x10000 ) {
            hash = 31 * hash + (0xD800 + ((code - 0x10000) >> 10));
            code = 0xDC00 + ((code - 0x10000) & 0x3FF);
        }
        hash = 31 * hash + code;
    }
    return static_cast<int>(hash);
}

String
String::substring(int beginIndex) const {
    if ( beginIndex <= 0 ) {
        return String(c_str());
    }
    const int sourceLength = length();
    if ( beginIndex >= sourceLength ) {
        return String();
    }
    return substring(beginIndex, sourceLength);
}

String
String::substring(int beginIndex, int endIndex) const {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *sourceRef = c_str();
    const int sourceLength = length();
    if ( beginIndex < 0 ) {
        beginIndex = 0;
    }
    if ( endIndex > sourceLength ) {
        endIndex = sourceLength;
    }
    if ( beginIndex >= sourceLength || endIndex <= beginIndex ) {
        return String();
    }
    const int sliceLength = endIndex - beginIndex;
    /// OWN: deleted in this function.
    char *slice = new char[static_cast<std::size_t>(sliceLength) + 1];
    for ( int i = 0; i < sliceLength; i++ ) {
        slice[i] = sourceRef[beginIndex + i];
    }
    slice[sliceLength] = '\0';
    String result(slice);
    delete[] slice;
    return result;
}

int
String::indexOf(char token, int fromIndex) const {
    if ( fromIndex < 0 ) {
        fromIndex = 0;
    }
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *sourceRef = c_str();
    const int sourceLength = length();
    if ( fromIndex >= sourceLength ) {
        return -1;
    }
    for ( int i = fromIndex; i < sourceLength; i++ ) {
        if ( sourceRef[i] == token ) {
            return i;
        }
    }
    return -1;
}

bool
String::startsWith(const char *prefixRef) const {
    if ( prefixRef == nullptr ) {
        return false;
    }
    const std::size_t prefixLength = std::strlen(prefixRef);
    const std::size_t sourceLength = std::strlen(c_str());
    if ( prefixLength > sourceLength ) {
        return false;
    }
    return std::strncmp(c_str(), prefixRef, prefixLength) == 0;
}

String
String::concat(const String &other) const {
    return concat(other.c_str());
}

String
String::concat(const char *otherRef) const {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *leftRef = c_str();
    /// BORROW: parameter `otherRef`, string constant; valid in this function; never deleted here.
    const char *rightRef = otherRef == nullptr ? "null" : otherRef;

    const std::size_t leftLength = std::strlen(leftRef);
    const std::size_t rightLength = std::strlen(rightRef);
    /// OWN: deleted in this function.
    char *joined = new char[leftLength + rightLength + 1];
    std::memcpy(joined, leftRef, leftLength);
    std::memcpy(joined + leftLength, rightRef, rightLength);
    joined[leftLength + rightLength] = '\0';

    String result(joined);
    delete[] joined;
    return result;
}

String
String::operator+(const String &other) const {
    return concat(other);
}

String
String::operator+(const char *otherRef) const {
    return concat(otherRef);
}

String &
String::operator+=(const String &other) {
    *this = concat(other);
    return *this;
}

String &
String::operator+=(const char *otherRef) {
    *this = concat(otherRef);
    return *this;
}

String
String::operator+(char other) const {
    const char text[2] = { other, '\0' };
    return concat(text);
}

String &
String::operator+=(char other) {
    const char text[2] = { other, '\0' };
    *this = concat(text);
    return *this;
}

int
String::lastIndexOf(char token) const {
    return lastIndexOf(token, length() - 1);
}

int
String::lastIndexOf(char token, int fromIndex) const {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *sourceRef = c_str();
    if ( fromIndex >= length() ) {
        fromIndex = length() - 1;
    }
    for ( int i = fromIndex; i >= 0; i-- ) {
        if ( sourceRef[i] == token ) {
            return i;
        }
    }
    return -1;
}

int
String::lastIndexOf(const String &text) const {
    return lastIndexOf(text, length());
}

int
String::lastIndexOf(const String &text, int fromIndex) const {
    const int textLength = text.length();
    const int start = length() - textLength;
    if ( fromIndex > start ) {
        fromIndex = start;
    }
    if ( fromIndex < 0 ) {
        return -1;
    }
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *sourceRef = c_str();
    for ( int i = fromIndex; i >= 0; i-- ) {
        if ( std::strncmp(sourceRef + i, text.c_str(), static_cast<std::size_t>(textLength)) == 0 ) {
            return i;
        }
    }
    return -1;
}

int
String::compareTo(const String &other) const {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const unsigned char *aRef = reinterpret_cast<const unsigned char *>(c_str());
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const unsigned char *bRef = reinterpret_cast<const unsigned char *>(other.c_str());
    int i = 0;
    while ( aRef[i] != '\0' && aRef[i] == bRef[i] ) {
        i++;
    }
    if ( aRef[i] != '\0' && bRef[i] != '\0' ) {
        return static_cast<int>(aRef[i]) - static_cast<int>(bRef[i]);
    }
    return length() - other.length();
}

String
String::valueOf(long long value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%lld", value);
    return String(buffer);
}

String
String::valueOf(unsigned long long value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%llu", value);
    return String(buffer);
}

String
String::valueOf(long value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%ld", value);
    return String(buffer);
}

String
String::valueOf(unsigned long value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%lu", value);
    return String(buffer);
}

String
String::valueOf(int value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%d", value);
    return String(buffer);
}

String
String::valueOf(unsigned int value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%u", value);
    return String(buffer);
}

String
String::valueOf(double value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%g", value);
    return String(buffer);
}

String
String::valueOf(float value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%g", static_cast<double>(value));
    return String(buffer);
}

String
String::format(const char *formatRef, ...) {
    va_list arguments;
    va_start(arguments, formatRef);
    String result = _CFormatter::toString(formatRef, arguments);
    va_end(arguments);
    return result;
}

bool
String::startsWith(const char *prefixRef, int offset) const {
    if ( prefixRef == nullptr || offset < 0 ) {
        return false;
    }
    const std::size_t prefixLength = std::strlen(prefixRef);
    const std::size_t sourceLength = std::strlen(c_str());
    if ( static_cast<std::size_t>(offset) > sourceLength ||
         prefixLength > sourceLength - static_cast<std::size_t>(offset) ) {
        return false;
    }
    return std::strncmp(c_str() + offset, prefixRef, prefixLength) == 0;
}

int
String::indexOf(const String &text, int fromIndex) const {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *sourceRef = c_str();
    const int sourceLength = length();
    if ( fromIndex < 0 ) {
        fromIndex = 0;
    }
    if ( fromIndex > sourceLength ) {
        return -1;
    }
    /// BORROW: result of `strstr`; valid in this function; never deleted here.
    const char *foundRef = std::strstr(sourceRef + fromIndex, text.c_str());
    return foundRef == nullptr ? -1 : static_cast<int>(foundRef - sourceRef);
}

bool
String::contains(const String &text) const {
    return indexOf(text) >= 0;
}

bool
String::endsWith(const String &suffix) const {
    const int sourceLength = length();
    const int suffixLength = suffix.length();
    return suffixLength <= sourceLength &&
        std::strcmp(c_str() + sourceLength - suffixLength,
                    suffix.c_str()) == 0;
}

String
String::replace(const String &target, const String &replacement) const {
    const int targetLength = target.length();
    if ( targetLength == 0 ) {
        return *this;
    }
    String result;
    int start = 0;
    int found;
    while ( (found = indexOf(target, start)) >= 0 ) {
        result += substring(start, found);
        result += replacement;
        start = found + targetLength;
    }
    result += substring(start);
    return result;
}

String
String::toUpperCase() const {
    String result(*this);
    const int resultLength = result.length();
    for ( int i = 0; i < resultLength; i++ ) {
        char c = result.value[i];
        if ( c >= 'a' && c <= 'z' ) {
            result.value[i] = static_cast<char>(c - 'a' + 'A');
        }
    }
    return result;
}

String
String::toLowerCase() const {
    String result(*this);
    const int resultLength = result.length();
    for ( int i = 0; i < resultLength; i++ ) {
        char c = result.value[i];
        if ( c >= 'A' && c <= 'Z' ) {
            result.value[i] = static_cast<char>(c - 'A' + 'a');
        }
    }
    return result;
}

/**
The same as toLowerCase().equals(other.toLowerCase()), without the copies:
the characters are compared one by one, the letters A to Z as a to z.
*/
bool
String::equalsIgnoreCase(const String &other) const {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *leftRef = c_str();
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *rightRef = other.c_str();
    for ( int i = 0; ; i++ ) {
        char a = leftRef[i];
        char b = rightRef[i];
        if ( a >= 'A' && a <= 'Z' ) {
            a = static_cast<char>(a - 'A' + 'a');
        }
        if ( b >= 'A' && b <= 'Z' ) {
            b = static_cast<char>(b - 'A' + 'a');
        }
        if ( a != b ) {
            return false;
        }
        if ( a == '\0' ) {
            return true;
        }
    }
}

String
String::trim() const {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *sourceRef = c_str();
    int begin = 0;
    int end = length();
    while ( begin < end &&
            static_cast<unsigned char>(sourceRef[begin]) <= ' ' ) {
        begin++;
    }
    while ( end > begin &&
            static_cast<unsigned char>(sourceRef[end - 1]) <= ' ' ) {
        end--;
    }
    return substring(begin, end);
}

String
operator+(const char *leftRef, const String &right) {
    return String(leftRef).concat(right);
}

}
