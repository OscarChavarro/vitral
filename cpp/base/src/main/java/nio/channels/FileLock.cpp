#include <cerrno>
#include <cstdio>

#include <sys/file.h>
#include <sys/stat.h>

#include "java/io/IOException.h"
#include "java/nio/channels/ClosedChannelException.h"
#include "java/nio/channels/FileChannel.h"
#include "java/nio/channels/FileLock.h"
#include "java/nio/channels/OverlappingFileLockException.h"
#include "java/nio/channels/_FileLockHold.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

namespace java {

namespace {

/**
The locks of this program, a list of the files that are locked.
*/
class FileLockTableEntry : public _FileLockHold {
  private:
    dev_t device;
    ino_t node;
    int descriptor;
    /// ARENA: next entry of the list, or null; each one is deleted by its channel.
    FileLockTableEntry *nextRef;

    /// ARENA: first entry of the list, or null.
    static FileLockTableEntry *firstRef;

    static ReentrantLock &
    guard()
    {
        // Never destroyed: a channel may be closed when the program ends
        /// SHARED: one object for the whole program.
        static ReentrantLock *instance = new ReentrantLock();
        return *instance;
    }

    FileLockTableEntry(const struct stat &file, int inDescriptor) :
        device(file.st_dev), node(file.st_ino), descriptor(inDescriptor), nextRef(firstRef) {}

  public:
    /**
    @return the entry of the file, or null when it is already in the table
    */
    /// OWN (return): new entry, or null; the caller deletes it.
    static FileLockTableEntry *
    add(const struct stat &file, int descriptor)
    {
        guard().lock();
        /// ARENA: entry of the list; valid in this function.
        FileLockTableEntry *entryRef = firstRef;
        while ( entryRef != nullptr && !(entryRef->device == file.st_dev && entryRef->node == file.st_ino) ) {
            entryRef = entryRef->nextRef;
        }
        /// OWN: returned to the caller.
        FileLockTableEntry *added = nullptr;
        if ( entryRef == nullptr ) {
            added = new FileLockTableEntry(file, descriptor);
            firstRef = added;
        }
        guard().unlock();
        return added;
    }

    ~FileLockTableEntry() override
    {
        // Closing the file is not enough: a child process may have it open too
        flock(descriptor, LOCK_UN);
        guard().lock();
        /// ARENA: link of the list to this entry; valid in this function.
        FileLockTableEntry **linkRef = &firstRef;
        while ( *linkRef != this ) {
            linkRef = &(*linkRef)->nextRef;
        }
        *linkRef = nextRef;
        guard().unlock();
    }
};

FileLockTableEntry *FileLockTableEntry::firstRef = nullptr;

}

FileLock::FileLock(FileChannel *lockedChannelRef, FILE *lockedStreamRef):
    channelRef(lockedChannelRef),
    streamRef(lockedStreamRef)
{
}

FileLock::~FileLock() {
}

bool
FileLock::isValid() const {
    return streamRef != nullptr && channelRef->isOpen();
}

void
FileLock::release() {
    if ( !channelRef->isOpen() ) {
        throw ClosedChannelException();
    }
    if ( streamRef == nullptr ) {
        return;
    }
    const int result = flock(fileno(streamRef), LOCK_UN);
    streamRef = nullptr;
    channelRef->_dropLockHold();
    if ( result != 0 ) {
        throw IOException("The file lock was not released");
    }
}

void
FileLock::close() {
    release();
}

// Here and not in FileChannel.cpp, which also builds without `flock` (the
// minimal kernel)
FileLock *
FileChannel::tryLock() {
    if ( streamRef == nullptr ) {
        throw ClosedChannelException();
    }
    struct stat file;
    if ( fstat(fileno(streamRef), &file) != 0 ) {
        throw IOException("The file can not be locked");
    }
    /// OWN: handed to `lockHold`, or deleted in this function.
    _FileLockHold *hold = FileLockTableEntry::add(file, fileno(streamRef));
    if ( hold == nullptr ) {
        throw OverlappingFileLockException();
    }
    int result;
    do {
        result = flock(fileno(streamRef), LOCK_EX | LOCK_NB);
    } while ( result != 0 && errno == EINTR );
    if ( result == 0 ) {
        lockHold = hold;
        return new FileLock(this, streamRef);
    }
    const bool isRefused = errno == EWOULDBLOCK;
    delete hold;
    if ( isRefused ) {
        return nullptr;
    }
    throw IOException("The file can not be locked");
}

}
