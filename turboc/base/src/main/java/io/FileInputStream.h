#ifndef __FILE_INPUT_STREAM__
#define __FILE_INPUT_STREAM__

#include <stdio.h>

#include "java/io/File.h"
#include "java/io/FileDescriptor.h"
#include "java/io/_FileDescriptorImpl.h"
#include "java/io/InputStream.h"
#include "java/nio/channels/FileChannel.h"
#include "java/nio/channels/_FileChannelImpl.h"

/**
C++ port of `java.io.FileInputStream`.
As in Java, the constructor throws `FileNotFoundException`, and reading a
closed stream or a read error throws `IOException`.

C++ port note: where a `throw` ends the program (VSDK_WITHOUT_EXCEPTIONS, as
in DOS) a file that can not be opened gives a stream that is not open:
`getFD().valid()` tells it, and it reads as empty.
*/
class FileInputStream : public InputStream {
  private:
    /// OWN: C stream opened by the constructor with a file name, null for a wrapped stream (see
    /// `FileInputStream(FILE*)`); closed with `fclose` in `close`, called by the destructor.
    FILE *ownedStream;
    /// BORROW: C stream in use: `ownedStream` or the one of the caller, null when it is not open;
    /// never closed through this pointer.
    FILE *streamRef;
    _FileDescriptorImpl fd;
    _FileChannelImpl channel;

    /// Bytes that can be read without waiting from a stream without positions
    int
    availableWithoutPosition() const;

  public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /**
    @throws NullPointerException when the name is null
    @throws FileNotFoundException when the file can not be opened
    */
    /// BORROW: `fileNameRef`: valid during the call; never deleted here.
    explicit FileInputStream(const char *fileNameRef);

    /**
    Reads a stream that is already open (as Java's `FileInputStream` over
    the `FileDescriptor.in` of `System.in`), sharing its buffer and position
    with the C stdio functions that use it. The stream is not closed by this
    object.
    @param openStreamRef i.e. `stdin`
    */
    /// BORROW: `openStreamRef`: C stream of the caller, such as `stdin`; must outlive this object;
    /// never closed here.
    explicit FileInputStream(FILE *openStreamRef);
    ~FileInputStream();

    int
    read();

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(unsigned char *bufferRef, int offset, int length);

    void
    close();

    void
    dispose();

    /**
    As Java: moves `count` bytes forward (backward when negative) and returns
    `count`; the position may end past the end of the file.
    @throws IOException when the position would be negative
    */
    long
    skip(long count);

    /**
    As Java: the bytes that can be read without waiting. In a file they are
    the ones up to its end; in a terminal, a pipe or a socket, the ones that
    have already arrived (0 at the end of the data too).
    @throws IOException when the stream is closed, or when the system can not
    tell it
    */
    int
    available();

    FileDescriptor &
    getFD();

    /**
    The channel of this stream (owned by it), to know or change the position
    and to know the size of the file.
    */
    /// BORROW (return): channel inside this object; valid while it lives; never deleted by the
    /// caller.
    FileChannel *
    getChannel();
private:
    // Not copyable: declared and not defined
    FileInputStream(const FileInputStream&);
    FileInputStream& operator=(const FileInputStream&);
};

#endif
