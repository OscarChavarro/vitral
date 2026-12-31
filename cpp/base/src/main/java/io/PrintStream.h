#ifndef __PRINT_STREAM__
#define __PRINT_STREAM__

#include <cstdarg>

#include "java/io/OutputStream.h"
#include "java/lang/Appendable.h"
namespace java {

/**
C++ port of `java.io.PrintStream`. As in Java, it never throws
`IOException`: a failed write, flush or close of the wrapped stream, or the
use of a closed one, is recorded, and `checkError` reports it.
*/
class PrintStream : public OutputStream, public Appendable {
  private:
    /// BORROW: stream of the caller; must outlive this one; `close` closes it but never deletes it.
    OutputStream *streamRef;
    bool autoFlush;
    mutable bool trouble;

    /// BORROW: `streamRef`, `textRef`: valid during the call; never deleted here.
    static void
    writeText(OutputStream *streamRef, const char *textRef);

    /// BORROW: `streamRef`, `formatRef`: valid during the call; never deleted here.
    static void
    writeFormatted(OutputStream *streamRef, const char *formatRef, va_list arguments);

  public:
    /// BORROW: `streamRef`: stream of the caller; must outlive this one; `close` closes it but
    /// never deletes it.
    explicit PrintStream(OutputStream *streamRef);

    /**
    @param autoFlush as Java: when true, the stream is flushed after each
    `println`, each `printf` and each text with a new line
    */
    /// BORROW: `streamRef`: stream of the caller; must outlive this one; `close` closes it but
    /// never deletes it.
    PrintStream(OutputStream *streamRef, bool autoFlush);

    void
    write(int value) override;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    write(const unsigned char *bufferRef, int offset, int length) override;

    /// BORROW: `formatRef`: valid during the call; never deleted here.
    PrintStream &
    printf(const char *formatRef, ...);

    PrintStream &
    append(const String &text) override;

    PrintStream &
    append(const String &text, int start, int end) override;

    PrintStream &
    append(char ch) override;

    /// BORROW: `textRef`: valid during the call; never deleted here.
    void
    print(const char *textRef) const;

    /// BORROW: `textRef`: valid during the call; never deleted here.
    void
    println(const char *textRef) const;

    void
    println() const;

    void
    flush() override;

    /**
    Closes the wrapped stream.
    */
    void
    close() override;

    /**
    As Java: flushes the stream when it is open and tells whether any
    operation on it failed.
    */
    bool
    checkError();
};

}

#endif
