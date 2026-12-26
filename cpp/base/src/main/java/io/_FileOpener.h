#ifndef __JAVA_FILE_OPENER__
#define __JAVA_FILE_OPENER__

#include <cstdio>

#include "java/lang/String.h"

namespace java {

/**
Opens the C streams of `FileInputStream`, `FileOutputStream` and
`RandomAccessFile` (internal to them), with the errors of the native `open` of
the JDK.
*/
class _FileOpener {
  public:
    /**
    @param modeRef mode of `fopen`
    @param otherModeRef mode to try when the first one fails, or null
    @return the open stream, never null
    @throws FileNotFoundException when the file can not be opened, or is a
    directory
    */
    /// BORROW: `modeRef`, `otherModeRef`: valid during the call; never deleted here.
    /// OWN (return): C stream; the caller closes it with `fclose`.
    static FILE *
    open(const String &name, const char *modeRef, const char *otherModeRef = nullptr);
};

}

#endif
