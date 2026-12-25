#ifndef __LOG_FILE__
#define __LOG_FILE__

#include "java/lang/String.h"

namespace java {
class OutputStream;
}

/**
C++ port of Java's `vsdk.toolkit.common.logging.LogFile`: a text that a
program writes piece by piece while it runs (a trace, a debug log), in a file
or in any other output stream. A log never stops the program: when a write
fails the log closes itself and writes nothing more. Logger writes its
reports into one when it is given one with Logger::setOutput; by default
they go to the standard error.

C++ port note: the log deletes the stream that it makes for a file name, and
only closes a stream that it is given, which stays owned by the caller.
*/
class LogFile {
  private:
    /// OWN: stream made by `open` with a file name, null when the stream is of the caller; deleted
    /// in `close`.
    java::OutputStream *ownedStream;
    /// BORROW: stream in use: `ownedStream` or the one of the caller, null when the log is not
    /// open; closed in `close`, never deleted through this pointer.
    java::OutputStream *streamRef;

  public:
    LogFile();
    /**
    Closes the log. If it is the output of Logger, the reports go to the
    standard error again.
    */
    ~LogFile();
    LogFile(const LogFile &) = delete;
    LogFile &operator=(const LogFile &) = delete;

    /**
    Creates (or truncates) the file, closing what the log had open before.
    @return false when the file can not be created
    */
    bool open(const java::String &fileName);

    /**
    Writes into the stream from now on, closing what the log had open before;
    the log closes the stream when it is closed.
    @return false for a null stream
    */
    /// BORROW: `outputStreamRef`: stream of the caller; must outlive its use by this log, which
    /// closes it but never deletes it.
    bool open(java::OutputStream *outputStreamRef);

    bool isOpen() const;

    /**
    Appends the text, in UTF-8 (nothing when the log is not open).
    */
    void write(const java::String &text);

    void close();
};

#endif
