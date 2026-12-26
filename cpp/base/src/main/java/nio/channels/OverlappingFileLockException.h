#ifndef __JAVA_OVERLAPPING_FILE_LOCK_EXCEPTION__
#define __JAVA_OVERLAPPING_FILE_LOCK_EXCEPTION__

#include "java/lang/IllegalStateException.h"

namespace java {

/**
Emulation of `java.nio.channels.OverlappingFileLockException`: this program
already has a lock of the file.
*/
class OverlappingFileLockException : public IllegalStateException {
  public:
    OverlappingFileLockException() : IllegalStateException() {}
    virtual ~OverlappingFileLockException() {}
};

}

#endif
