#include <stdarg.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/OutputStream.h"
#include "java/util/Formatter.h"
#include "java/util/_CFormatter.h"

String
Formatter::appendText(const String &left, const String &right) {
    const char *leftRaw = left.c_str();
    const char *rightRaw = right.c_str();
    const size_t leftLength = strlen(leftRaw);
    const size_t rightLength = strlen(rightRaw);

    char *joined = new char[leftLength + rightLength + 1];
    memcpy(joined, leftRaw, leftLength);
    memcpy(joined + leftLength, rightRaw, rightLength);
    joined[leftLength + rightLength] = '\0';

    String result(joined);
    delete[] joined;
    return result;
}

String
Formatter::formatToString(const char *formatText, va_list arguments) {
    return _CFormatter::toString(formatText, arguments);
}

Formatter::Formatter():
    outputStream(NULL),
    content(),
    closed(FALSE)
{
}

Formatter::Formatter(OutputStream *outputStream):
    outputStream(outputStream),
    content(),
    closed(FALSE)
{
}

Formatter::~Formatter() {
    close();
}

OutputStream *
Formatter::out() const {
    return outputStream;
}

void
Formatter::flush() {
    if ( closed || outputStream == NULL ) {
        return;
    }
    outputStream->flush();
}

void
Formatter::close() {
    if ( closed ) {
        return;
    }
    flush();
    outputStream = NULL;
    closed = TRUE;
}

Formatter &
Formatter::format(const char *formatText, ...) {
    if ( closed || formatText == NULL ) {
        return *this;
    }

    va_list arguments;
    va_start(arguments, formatText);
    const String text = formatToString(formatText, arguments);
    va_end(arguments);

    content = appendText(content, text);
    if ( outputStream != NULL && !text.isEmpty() ) {
        outputStream->write(((const unsigned char *)(text.c_str())), 0, text.length());
    }
    return *this;
}

int
Formatter::format(char *buffer, int bufferSize, const char *formatText, ...) {
    va_list arguments;
    va_start(arguments, formatText);
    const int written = _CFormatter::vformat(buffer, bufferSize, formatText, arguments);
    va_end(arguments);
    return written;
}
