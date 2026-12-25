#ifndef __PRINT_WRITER__
#define __PRINT_WRITER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"


/**
Emulation of `java.io.PrintWriter` writing text to a byte stream. It
stands for `new PrintWriter(new OutputStreamWriter(out,
StandardCharsets.UTF_8), autoFlush)`: the strings of the port are UTF-8
bytes. As in Java, it never throws: write errors are reported by
`checkError`. The stream is not owned.
*/
class PrintWriter {
  private:
    /// BORROW: stream of the caller; must outlive this writer; never closed nor deleted here.
    OutputStream *outRef;
    BOOLEAN autoFlush;
    BOOLEAN error;

  public:
    /// BORROW: `outRef`: stream of the caller; must outlive this writer; never closed nor deleted
    /// here.
    PrintWriter(OutputStream *outRef, BOOLEAN autoFlush);

    void
    print(const String &text);

    /**
    Writes the text and a line separator ("\n"), flushing the stream when
    auto flush is enabled.
    */
    void
    println(const String &text);

    void
    flush();

    /**
    Flushes the stream.
    @return true if a write failed (i.e. the peer closed the connection)
    */
    BOOLEAN
    checkError();
};


#endif
