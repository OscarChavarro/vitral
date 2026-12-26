#ifndef __FILE_CHANNEL__
#define __FILE_CHANNEL__

#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"

class FileLock;
class _FileLockHold;

/**
C++ port of the positioning part and the exclusive lock of `java.nio.channels.FileChannel`: the
channel of a `FileInputStream`, `FileOutputStream` or `RandomAccessFile`
(`getChannel`), which owns it. Changing the channel position changes the
position of its stream, as in Java. The operations throw `IOException` when
the channel is closed or the operation fails.
*/
class FileChannel {
  private:
    FileChannel(const FileChannel &);
    FileChannel &operator=(const FileChannel &);

  protected:
    /// BORROW: C stream of the file stream that holds this channel; null once that one is closed;
    /// never closed here.
    FILE *streamRef;

    /// OWN: place in the locks of this program, null without the lock of the file; deleted in
    /// `_dropLockHold`, called when the lock is released, the channel is closed or destroyed.
    _FileLockHold *lockHold;

    // As in Java, the channels are made by the file streams
    FileChannel() : streamRef(NULL), lockHold(NULL) {}
    ~FileChannel();

  public:
    BOOLEAN
    isOpen() const;

    /**
    Current byte position.
    */
    long
    position();

    /**
    Moves to the byte `newPosition` (past the end is allowed, as in Java).
    @throws IllegalArgumentException when `newPosition` is negative
    */
    /// BORROW (return): this object; never deleted by the caller.
    FileChannel *
    position(long newPosition);

    /**
    Current size of the file in bytes.
    */
    long
    size();

    /**
    Asks for the exclusive lock of the whole file, without waiting.
    @return the lock, or null when another program has it
    @throws ClosedChannelException when the channel is closed
    @throws OverlappingFileLockException when this program already has the
    lock of the file, with this channel or another one
    @throws IOException when the system can not lock the file
    */
    /// OWN (return): new object, or null; the caller deletes it.
    FileLock *
    tryLock();

    /**
    Internal to `FileLock`: forgets that this program has the lock.
    */
    void
    _dropLockHold();
};

#endif
