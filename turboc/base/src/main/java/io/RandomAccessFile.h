#ifndef __RANDOM_ACCESS_FILE__
#define __RANDOM_ACCESS_FILE__

#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/FileDescriptor.h"
#include "java/io/_FileDescriptorImpl.h"
#include "java/lang/String.h"
#include "java/nio/channels/FileChannel.h"
#include "java/nio/channels/_FileChannelImpl.h"

/**
C++ port of `java.io.RandomAccessFile`: a file read and written at any byte
position. Mode `"r"` opens for reading, mode `"rw"` for reading and writing;
as in Java, `"rw"` creates the file when it does not exist and does not
truncate it (use `setLength(0)` for that). Failed operations throw
`IOException`, as in Java; an unknown mode throws `IllegalArgumentException`.
Deviation from Java: the constructor does not throw `FileNotFoundException`;
`getFD().valid()` tells whether the file could be opened, and a file that is
not open behaves as a closed one. The `DataInput`/`DataOutput` methods are
not ported: `vsdk/toolkit/io/FilePersistenceElement` reads and writes the values
through the streams of the file.
*/
class RandomAccessFile {
  private:
    /// OWN: C stream opened by this object; closed with `fclose` in `close` or in the destructor.
    FILE *stream;
    BOOLEAN writable;
    // C streams need a positioning call between a read and a write
    int lastOperation;
    _FileDescriptorImpl fd;
    _FileChannelImpl channel;

    /// BORROW (return): C stream of this object; valid until `close`; never closed by the caller.
    FILE *
    openStream();

    void
    switchTo(int operation);

  public:
    RandomAccessFile(const String &name, const String &mode);
    virtual ~RandomAccessFile();

    FileDescriptor &
    getFD();

    /// BORROW (return): channel inside this object; valid while it lives; never deleted by the
    /// caller.
    FileChannel *
    getChannel();

    int
    read();

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(unsigned char *bufferRef, int offset, int length);

    int
    skipBytes(int count);

    void
    write(int value);

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    write(const unsigned char *bufferRef, int offset, int length);

    long
    getFilePointer();

    void
    seek(long newPosition);

    long
    length();

    void
    setLength(long newLength);

    void
    close();
private:
    // Not copyable: declared and not defined
    RandomAccessFile(const RandomAccessFile&);
    RandomAccessFile& operator=(const RandomAccessFile&);
};

#endif
