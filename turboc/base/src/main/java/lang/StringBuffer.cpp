#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/StringBuffer.h"
#include "java/lang/StringIndexOutOfBoundsException.h"

StringBuffer::StringBuffer() : builder(), lock() {
}

StringBuffer::StringBuffer(const String &text) : builder(text), lock() {
}

StringBuffer::~StringBuffer() {
}

int
StringBuffer::length() const {
    lockOf().lock();
    const int count = builder.length();
    lockOf().unlock();
    return count;
}

char
StringBuffer::charAt(int index) const {
    lockOf().lock();
    const int count = builder.length();
    const char value = builder.charAt(index);
    lockOf().unlock();
    if ( index < 0 || index >= count ) {
        String message("index ");
        message += String::valueOf(index);
        message += ", length ";
        message += String::valueOf(count);
        throw StringIndexOutOfBoundsException(message);
    }
    return value;
}

String
StringBuffer::subSequence(int start, int end) const {
    // The copy is taken with the lock, and its range is checked without it
    const StringBuilder text(toString());
    return text.subSequence(start, end);
}

void
StringBuffer::setLength(int newLength) {
    if ( newLength < 0 ) {
        throw StringIndexOutOfBoundsException(newLength);
    }
    lock.lock();
    builder.setLength(newLength);
    lock.unlock();
}

StringBuffer &
StringBuffer::append(const String &text, int start, int end) {
    // Checked, and may throw, before the lock is taken
    StringBuilder part;
    part.append(text, start, end);
    return append(part.toString());
}

StringBuffer &
StringBuffer::append(const String &text) {
    lock.lock();
    builder.append(text);
    lock.unlock();
    return *this;
}

StringBuffer &
StringBuffer::append(const char *textRef) {
    lock.lock();
    builder.append(textRef);
    lock.unlock();
    return *this;
}

StringBuffer &
StringBuffer::append(char ch) {
    lock.lock();
    builder.append(ch);
    lock.unlock();
    return *this;
}

StringBuffer &
StringBuffer::append(int value) {
    lock.lock();
    builder.append(value);
    lock.unlock();
    return *this;
}

StringBuffer &
StringBuffer::append(long value) {
    lock.lock();
    builder.append(value);
    lock.unlock();
    return *this;
}

#ifdef VSDK_HAS_LONG_LONG
StringBuffer &
StringBuffer::append(long long value) {
    lock.lock();
    builder.append(value);
    lock.unlock();
    return *this;
}
#endif

StringBuffer &
StringBuffer::append(double value) {
    lock.lock();
    builder.append(value);
    lock.unlock();
    return *this;
}

StringBuffer &
StringBuffer::appendBoolean(BOOLEAN value) {
    lock.lock();
    builder.appendBoolean(value);
    lock.unlock();
    return *this;
}

void
StringBuffer::appendText(const String &text) {
    append(text);
}

void
StringBuffer::appendRange(const String &text, int start, int end) {
    append(text, start, end);
}

void
StringBuffer::appendCharacter(char ch) {
    append(ch);
}

String
StringBuffer::toString() const {
    lockOf().lock();
    const String text = builder.toString();
    lockOf().unlock();
    return text;
}
