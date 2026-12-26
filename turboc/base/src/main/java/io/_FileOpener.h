#ifndef __FILE_OPENER__
#define __FILE_OPENER__

#include <stdio.h>

#include "java/lang/String.h"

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
    @return the open stream
    @throws FileNotFoundException when the file can not be opened, or is a
    directory (where a `throw` ends the program, VSDK_WITHOUT_EXCEPTIONS, it
    gives null)
    */
    /// BORROW: `modeRef`, `otherModeRef`: valid during the call; never deleted here.
    /// OWN (return): C stream, or null; the caller closes it with `fclose`.
    static FILE *
    open(const String &name, const char *modeRef, const char *otherModeRef = NULL);
};

#endif
