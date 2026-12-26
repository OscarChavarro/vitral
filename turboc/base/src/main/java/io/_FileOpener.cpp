#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/io/FileNotFoundException.h"
#include "java/io/_FileOpener.h"

FILE *
_FileOpener::open(const String &name, const char *modeRef, const char *otherModeRef) {
    // The C library opens a directory for reading; the JDK refuses it
    const BOOLEAN directory = File(name).isDirectory();
    /// OWN: returned to the caller.
    FILE *stream = NULL;
    if ( !name.isEmpty() && !directory ) {
        const String platformName = File::toPlatformName(name);
        stream = fopen(platformName.c_str(), modeRef);
        if ( stream == NULL && otherModeRef != NULL ) {
            stream = fopen(platformName.c_str(), otherModeRef);
        }
    }
    else {
        errno = ENOENT;
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    if ( stream == NULL ) {
        const String reason = directory ? "Is a directory" : ((const char *)(strerror(errno)));
        throw FileNotFoundException(name + " (" + reason + ")");
    }
#endif
    return stream;
}
