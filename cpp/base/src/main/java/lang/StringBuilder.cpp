#include <cstring>

#include "java/lang/Double.h"
#include "java/lang/Float.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/StringBuilder.h"
#include "java/lang/StringIndexOutOfBoundsException.h"
namespace java {

void
StringBuilder::ensureCapacity(int requiredLength) {
    if ( requiredLength + 1 <= capacity ) {
        return;
    }
    int newCapacity = capacity <= 0 ? 16 : capacity;
    while ( newCapacity < requiredLength + 1 ) {
        newCapacity *= 2;
    }
    /// OWN: handed to `value`.
    char *newValue = new char[static_cast<std::size_t>(newCapacity)];
    if ( value == nullptr ) {
        newValue[0] = '\0';
    } else {
        // Not `strcpy`, as `setLength` may add null characters
        std::memcpy(newValue, value, static_cast<std::size_t>(lengthValue) + 1);
        delete[] value;
    }
    value = newValue;
    capacity = newCapacity;
}

void
StringBuilder::assignText(const char *textRef, int textLength) {
    ensureCapacity(textLength);
    if ( textLength > 0 ) {
        std::memcpy(value, textRef, static_cast<std::size_t>(textLength));
    }
    value[textLength] = '\0';
    lengthValue = textLength;
}

StringBuilder::StringBuilder():
    value(nullptr),
    lengthValue(0),
    capacity(0)
{
    ensureCapacity(0);
    value[0] = '\0';
}

StringBuilder::StringBuilder(const StringBuilder &other):
    Appendable(),
    CharSequence(),
    value(nullptr),
    lengthValue(0),
    capacity(0)
{
    assignText(other.value, other.lengthValue);
}

StringBuilder::StringBuilder(const String &text):
    value(nullptr),
    lengthValue(0),
    capacity(0)
{
    assignText(text.c_str(), text.length());
}

StringBuilder::~StringBuilder() {
    dispose();
}

void
StringBuilder::dispose() {
    if ( value != nullptr ) {
        delete[] value;
        value = nullptr;
    }
    lengthValue = 0;
    capacity = 0;
}

StringBuilder &
StringBuilder::operator=(const StringBuilder &other) {
    if ( this != &other ) {
        assignText(other.value, other.lengthValue);
    }
    return *this;
}

int
StringBuilder::length() const {
    return lengthValue;
}

char
StringBuilder::charAt(int index) const {
    if ( index < 0 || index >= lengthValue ) {
        return '\0';
    }
    return value[index];
}

String
StringBuilder::subSequence(int start, int end) const {
    if ( start < 0 || start > end || end > lengthValue ) {
        String message("start ");
        message += String::valueOf(start);
        message += ", end ";
        message += String::valueOf(end);
        message += ", length ";
        message += String::valueOf(lengthValue);
        throw StringIndexOutOfBoundsException(message);
    }
    StringBuilder part;
    part.append(value, start, end - start);
    return part.toString();
}

void
StringBuilder::setLength(int newLength) {
    if ( newLength < 0 ) {
        throw IndexOutOfBoundsException("StringBuilder::setLength: negative length");
    }
    if ( newLength > lengthValue ) {
        ensureCapacity(newLength);
        std::memset(value + lengthValue, 0, static_cast<std::size_t>(newLength - lengthValue + 1));
    }
    else if ( value != nullptr ) {
        value[newLength] = '\0';
    }
    lengthValue = newLength;
}

StringBuilder &
StringBuilder::append(const String &text) {
    return append(text.c_str());
}

StringBuilder &
StringBuilder::append(const String &text, int start, int end) {
    if ( start < 0 || start > end || end > text.length() ) {
        throw IndexOutOfBoundsException("StringBuilder::append: range not in the text");
    }
    return append(text.c_str(), start, end - start);
}

StringBuilder &
StringBuilder::append(const char *textRef) {
    if ( textRef == nullptr ) {
        return *this;
    }
    const int textLength = static_cast<int>(std::strlen(textRef));
    if ( textLength <= 0 ) {
        return *this;
    }
    ensureCapacity(lengthValue + textLength);
    // Copied at the known end (`strcat` would scan the whole text on each
    // append, making long builders quadratic)
    std::memcpy(value + lengthValue, textRef, static_cast<std::size_t>(textLength) + 1);
    lengthValue += textLength;
    return *this;
}

StringBuilder &
StringBuilder::append(const char *textRef, int offset, int textLength) {
    if ( textRef == nullptr || textLength <= 0 ) {
        return *this;
    }
    ensureCapacity(lengthValue + textLength);
    std::memcpy(value + lengthValue, textRef + offset, static_cast<std::size_t>(textLength));
    lengthValue += textLength;
    value[lengthValue] = '\0';
    return *this;
}

StringBuilder &
StringBuilder::append(char ch) {
    ensureCapacity(lengthValue + 1);
    value[lengthValue] = ch;
    lengthValue++;
    value[lengthValue] = '\0';
    return *this;
}

StringBuilder &
StringBuilder::append(int value) {
    return append(String::valueOf(value));
}

StringBuilder &
StringBuilder::append(long value) {
    return append(String::valueOf(value));
}

StringBuilder &
StringBuilder::append(long long value) {
    return append(String::valueOf(value));
}

StringBuilder &
StringBuilder::append(unsigned int value) {
    return append(String::valueOf(value));
}

StringBuilder &
StringBuilder::append(unsigned long value) {
    return append(String::valueOf(value));
}

StringBuilder &
StringBuilder::append(unsigned long long value) {
    return append(String::valueOf(value));
}

StringBuilder &
StringBuilder::append(double value) {
    return append(Double::toString(value));
}

StringBuilder &
StringBuilder::append(float value) {
    return append(Float::toString(value));
}

StringBuilder &
StringBuilder::append(bool value) {
    return append(value ? "true" : "false");
}

String
StringBuilder::toString() const {
    return String(value);
}

}
