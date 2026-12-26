#ifndef __OVERLAPPING_LOCK_EXCEPTION__
#define __OVERLAPPING_LOCK_EXCEPTION__

#include "java/lang/IllegalStateException.h"

/**
Emulation of `java.nio.channels.OverlappingFileLockException`: this program
already has a lock of the file.
*/
class OverlappingFileLockException : public IllegalStateException {
  public:
    OverlappingFileLockException() : IllegalStateException() {}
    virtual ~OverlappingFileLockException() {}
};

#endif
