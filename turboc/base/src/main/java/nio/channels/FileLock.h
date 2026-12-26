#ifndef __FILE_LOCK__
#define __FILE_LOCK__

#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/AutoCloseable.h"

class FileChannel;

/**
C++ port of the exclusive locks of `java.nio.channels.FileLock`: the lock of
a whole file, that `FileChannel::tryLock` gives. It is held for the program,
and only stops the programs that ask for it too. The system releases it when
the file is closed or the program ends, in any way.

The lock is the one of `flock` of the system, the same of the command
`flock` of the shell. As in Java, asking for a second lock of a file in the
same program throws `OverlappingFileLockException`.

C++ port note: DOS has no `flock`, so the DOS build leaves out FileLock.cpp
(see scripts/map_to_83.py).
*/
class FileLock : public AutoCloseable {
  private:
    FileLock(const FileLock &);
    FileLock &operator=(const FileLock &);

    /// BORROW: channel of the file stream that has the lock; must outlive this lock; never deleted
    /// here.
    FileChannel *channelRef;
    /// BORROW: C stream of the file stream that has the lock; only used while the
    /// channel is open; null once released; never closed here.
    FILE *streamRef;

  public:
    /// BORROW: `lockedChannelRef`, `lockedStreamRef`: channel and C stream of the locked file; not
    /// closed here.
    FileLock(FileChannel *lockedChannelRef, FILE *lockedStreamRef);
    /**
    Does not release the lock: the file stream does it when it is closed.
    */
    virtual ~FileLock();

    /**
    @return false once the lock is released or its channel is closed
    */
    BOOLEAN
    isValid() const;

    /**
    Releases the lock, before its file stream is closed. The second time it
    does nothing.
    @throws ClosedChannelException when the channel is closed
    @throws IOException when the system does not release it
    */
    void
    release();

    /**
    As `release`.
    */
    virtual void
    close();
};

#endif
