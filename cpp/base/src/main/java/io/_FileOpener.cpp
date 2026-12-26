#include <cerrno>
#include <cstring>

#include "java/io/File.h"
#include "java/io/FileNotFoundException.h"
#include "java/io/_FileOpener.h"

namespace java {

FILE *
_FileOpener::open(const String &name, const char *modeRef, const char *otherModeRef) {
    // The C library opens a directory for reading; the JDK refuses it
    if ( File(name).isDirectory() ) {
        throw FileNotFoundException(name + " (Is a directory)");
    }
    /// OWN: returned to the caller.
    FILE *stream = std::fopen(name.c_str(), modeRef);
    if ( stream == nullptr && otherModeRef != nullptr ) {
        stream = std::fopen(name.c_str(), otherModeRef);
    }
    if ( stream == nullptr ) {
        throw FileNotFoundException(name + " (" + std::strerror(errno) + ")");
    }
    return stream;
}

}
