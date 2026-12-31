#include <cstdio>
#include <cstring>

#include "java/io/IOException.h"
#include "java/io/PrintStream.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/_CFormatter.h"
namespace java {

PrintStream::PrintStream(OutputStream *streamRef):
    streamRef(streamRef), autoFlush(false), trouble(false)
{
}

PrintStream::PrintStream(OutputStream *streamRef, bool autoFlush):
    streamRef(streamRef), autoFlush(autoFlush), trouble(false)
{
}

void
PrintStream::writeText(OutputStream *streamRef, const char *textRef) {
    const int length = textRef == nullptr ? 0 : static_cast<int>(std::strlen(textRef));
    if ( length <= 0 ) {
        return;
    }
    streamRef->write(reinterpret_cast<const unsigned char *>(textRef), 0, length);
}

void
PrintStream::writeFormatted(OutputStream *streamRef, const char *formatRef, va_list arguments) {
    const String text = _CFormatter::toString(formatRef, arguments);
    writeText(streamRef, text.c_str());
}

void
PrintStream::write(int value) {
    if ( streamRef == nullptr ) {
        trouble = true;
        return;
    }
    try {
        streamRef->write(value);
        if ( autoFlush && value == '\n' ) {
            streamRef->flush();
        }
    }
    catch ( const IOException & ) {
        trouble = true;
    }
}

void
PrintStream::write(const unsigned char *bufferRef, int offset, int length) {
    if ( streamRef == nullptr ) {
        trouble = true;
        return;
    }
    try {
        streamRef->write(bufferRef, offset, length);
        if ( autoFlush ) {
            streamRef->flush();
        }
    }
    catch ( const IOException & ) {
        trouble = true;
    }
}

PrintStream &
PrintStream::printf(const char *formatRef, ...) {
    if ( streamRef == nullptr ) {
        trouble = true;
        return *this;
    }
    if ( formatRef == nullptr ) {
        return *this;
    }
    va_list arguments;
    va_start(arguments, formatRef);
    try {
        writeFormatted(streamRef, formatRef, arguments);
        if ( autoFlush ) {
            streamRef->flush();
        }
    }
    catch ( const IOException & ) {
        trouble = true;
    }
    va_end(arguments);
    return *this;
}

PrintStream &
PrintStream::append(const String &text) {
    print(text.c_str());
    return *this;
}

PrintStream &
PrintStream::append(const String &text, int start, int end) {
    if ( start < 0 || start > end || end > text.length() ) {
        throw IndexOutOfBoundsException("PrintStream::append: range not in the text");
    }
    return append(text.substring(start, end));
}

PrintStream &
PrintStream::append(char ch) {
    const char text[] = {ch, '\0'};
    print(text);
    return *this;
}

void
PrintStream::print(const char *textRef) const {
    if ( streamRef == nullptr ) {
        trouble = true;
        return;
    }
    try {
        writeText(streamRef, textRef);
        if ( autoFlush && textRef != nullptr && std::strchr(textRef, '\n') != nullptr ) {
            streamRef->flush();
        }
    }
    catch ( const IOException & ) {
        trouble = true;
    }
}

void
PrintStream::println(const char *textRef) const {
    if ( streamRef == nullptr ) {
        trouble = true;
        return;
    }
    try {
        writeText(streamRef, textRef);
        streamRef->write('\n');
        if ( autoFlush ) {
            streamRef->flush();
        }
    }
    catch ( const IOException & ) {
        trouble = true;
    }
}

void
PrintStream::println() const {
    if ( streamRef == nullptr ) {
        trouble = true;
        return;
    }
    try {
        streamRef->write('\n');
        if ( autoFlush ) {
            streamRef->flush();
        }
    }
    catch ( const IOException & ) {
        trouble = true;
    }
}

void
PrintStream::flush() {
    if ( streamRef == nullptr ) {
        trouble = true;
        return;
    }
    try {
        streamRef->flush();
    }
    catch ( const IOException & ) {
        trouble = true;
    }
}

void
PrintStream::close() {
    if ( streamRef == nullptr ) {
        return;
    }
    try {
        streamRef->close();
    }
    catch ( const IOException & ) {
        trouble = true;
    }
    streamRef = nullptr;
}

bool
PrintStream::checkError() {
    if ( streamRef != nullptr ) {
        flush();
    }
    return trouble;
}

}
