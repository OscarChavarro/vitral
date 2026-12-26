#ifndef __JAVA_FILE_CHANNEL_IMPL__
#define __JAVA_FILE_CHANNEL_IMPL__

#include <cstdio>

#include "java/nio/channels/FileChannel.h"

namespace java {

/**
The channel of a file stream (internal to `FileInputStream`,
`FileOutputStream` and `RandomAccessFile`, as `sun.nio.ch.FileChannelImpl`
in the JDK), over the C stream of the file.
*/
class _FileChannelImpl : public FileChannel {
  public:
    /// BORROW: `fileStreamRef`: C stream of the file stream that holds this channel, or null; never
    /// closed here.
    void
    setStream(FILE *fileStreamRef)
    {
        if ( fileStreamRef == nullptr ) {
            _dropLockHold();
        }
        streamRef = fileStreamRef;
    }
};

}

#endif
