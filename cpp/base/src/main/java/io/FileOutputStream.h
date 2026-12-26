#ifndef __FILE_OUTPUT_STREAM__
#define __FILE_OUTPUT_STREAM__

#include <cstdio>

#include "java/io/File.h"
#include "java/io/FileDescriptor.h"
#include "java/io/_FileDescriptorImpl.h"
#include "java/io/OutputStream.h"
#include "java/nio/channels/FileChannel.h"
#include "java/nio/channels/_FileChannelImpl.h"
namespace java {

/**
C++ port of `java.io.FileOutputStream`.
As in Java, the constructor throws `FileNotFoundException`, and writing to a
closed stream, or a write, flush or close error, throws `IOException` (the
destructor closes without throwing).
*/
class FileOutputStream : public OutputStream {
  private:
    /// OWN: C stream opened by the constructor with a file name, null for a wrapped stream (see
    /// `FileOutputStream(FILE*)`); closed with `fclose` in `close`.
    FILE *ownedStream;
    /// BORROW: C stream in use: `ownedStream` or the one of the caller, null when it is not open;
    /// never closed through this pointer.
    FILE *streamRef;
    _FileDescriptorImpl fd;
    _FileChannelImpl channel;

    void
    closeQuietly();

  public:
    /**
    @throws NullPointerException when the name is null
    @throws FileNotFoundException when the file can not be opened
    */
    /// BORROW: `fileNameRef`: valid during the call; never deleted here.
    explicit FileOutputStream(const char *fileNameRef);

    /**
    Writes to a stream that is already open (as Java's `FileOutputStream`
    over the `FileDescriptor.out`/`err` of `System.out`/`err`), sharing its
    buffer and position with the C stdio functions that use it. The stream
    is not closed by this object.
    @param openStreamRef i.e. `stdout` or `stderr`
    */
    /// BORROW: `openStreamRef`: C stream of the caller, such as `stdout`; must outlive this object;
    /// never closed here.
    explicit FileOutputStream(FILE *openStreamRef);
    FileOutputStream(const FileOutputStream &) = delete;
    FileOutputStream &operator=(const FileOutputStream &) = delete;
    ~FileOutputStream() override;

    void
    write(int value) override;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    write(const unsigned char *bufferRef, int offset, int length) override;

    void
    flush() override;

    void
    close() override;

    void
    dispose() override;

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
};

}

#endif
