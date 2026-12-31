#include <cstdarg>

#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/io/PrintStream.h"
#include "java/lang/NullPointerException.h"
#include "java/lang/StringBuilder.h"
#include "java/util/Formatter.h"
#include "java/util/FormatterClosedException.h"
#include "java/util/_CFormatter.h"
namespace java {

namespace {

/**
Buffered text over a byte stream: the `BufferedWriter` used by the JDK.
*/
class StreamAppendable : public Appendable, public Closeable, public Flushable {
  private:
    /// BORROW: stream of the caller; must outlive this object, which closes it but never deletes
    /// it.
    OutputStream *streamRef;
    StringBuilder buffer;

    void
    writeBuffer() {
        const String text = buffer.toString();
        buffer.setLength(0);
        if ( !text.isEmpty() ) {
            streamRef->write(reinterpret_cast<const unsigned char *>(text.c_str()), 0, text.length());
        }
    }

    StreamAppendable &
    writeFullBuffer() {
        if ( buffer.length() >= 8192 ) {
            writeBuffer();
        }
        return *this;
    }

  public:
    /// BORROW: `streamRef`: stream of the caller; must outlive this object, which closes it but
    /// never deletes it.
    explicit StreamAppendable(OutputStream *streamRef) : streamRef(streamRef), buffer() {}

    StreamAppendable &
    append(const String &text) override {
        buffer.append(text);
        return writeFullBuffer();
    }

    StreamAppendable &
    append(const String &text, int start, int end) override {
        buffer.append(text, start, end);
        return writeFullBuffer();
    }

    StreamAppendable &
    append(char ch) override {
        buffer.append(ch);
        return writeFullBuffer();
    }

    void
    flush() override {
        writeBuffer();
        streamRef->flush();
    }

    /// The exception is the one of the text, or else the one of closing the stream, or else the
    /// one of its `flush`, as in Java.
    void
    close() override {
        try {
            writeBuffer();
        }
        catch ( const IOException & ) {
            try {
                streamRef->close();
            }
            catch ( const IOException & ) {
                // The one of the text is kept
            }
            throw;
        }
        try {
            streamRef->flush();
        }
        catch ( const IOException & ) {
            streamRef->close();
            throw;
        }
        streamRef->close();
    }
};

}

Formatter::Formatter():
    ownDestination(new StringBuilder()),
    destinationRef(ownDestination),
    lastException(nullptr)
{
}

Formatter::Formatter(Appendable *destinationRef):
    ownDestination(destinationRef == nullptr ? new StringBuilder() : nullptr),
    destinationRef(destinationRef == nullptr ? ownDestination : destinationRef),
    lastException(nullptr)
{
}

Formatter::Formatter(PrintStream *streamRef):
    ownDestination(nullptr),
    destinationRef(streamRef),
    lastException(nullptr)
{
}

Formatter::Formatter(OutputStream *streamRef):
    ownDestination(new StreamAppendable(streamRef)),
    destinationRef(ownDestination),
    lastException(nullptr)
{
}

Formatter::~Formatter() {
    delete ownDestination;
    delete lastException;
}

void
Formatter::checkOpen() const {
    if ( destinationRef == nullptr ) {
        throw FormatterClosedException();
    }
}

void
Formatter::recordException(const IOException &exception) {
    /// OWN: handed to `lastException`.
    IOException *copy = new IOException(exception);
    delete lastException;
    lastException = copy;
}

Formatter &
Formatter::format(const char *formatTextRef, ...) {
    checkOpen();
    if ( formatTextRef == nullptr ) {
        throw NullPointerException();
    }

    va_list arguments;
    va_start(arguments, formatTextRef);
    const String text = _CFormatter::toString(formatTextRef, arguments);
    va_end(arguments);

    try {
        destinationRef->append(text);
    }
    catch ( const IOException &exception ) {
        recordException(exception);
    }
    return *this;
}

Appendable *
Formatter::out() const {
    checkOpen();
    return destinationRef;
}

String
Formatter::toString() const {
    checkOpen();
    /// BORROW: `destinationRef`; valid in this function; never deleted here.
    const StringBuilder *builderRef = dynamic_cast<const StringBuilder *>(destinationRef);
    return builderRef == nullptr ? String("") : builderRef->toString();
}

void
Formatter::flush() {
    checkOpen();
    /// BORROW: `destinationRef`; valid in this function; never deleted here.
    Flushable *flushableRef = dynamic_cast<Flushable *>(destinationRef);
    if ( flushableRef == nullptr ) {
        return;
    }
    try {
        flushableRef->flush();
    }
    catch ( const IOException &exception ) {
        recordException(exception);
    }
}

void
Formatter::close() {
    if ( destinationRef == nullptr ) {
        return;
    }
    /// BORROW: `destinationRef`; valid in this function; never deleted here.
    Closeable *closeableRef = dynamic_cast<Closeable *>(destinationRef);
    destinationRef = nullptr;
    try {
        if ( closeableRef != nullptr ) {
            closeableRef->close();
        }
    }
    catch ( const IOException &exception ) {
        recordException(exception);
    }
    delete ownDestination;
    ownDestination = nullptr;
}

const IOException *
Formatter::ioException() const {
    return lastException;
}

}
