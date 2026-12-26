#include <cstring>

#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileNotFoundException.h"
#include "java/io/FileOutputStream.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/wrapper/FileUncompressWrapper.h"
#include "vsdk/toolkit/io/wrapper/PipeInputStream.h"
#include "vsdk/toolkit/io/wrapper/PipeOutputStream.h"
#include "vsdk/toolkit/io/wrapper/StreamOpenMode.h"

namespace {

// Extension, program that reads and program that writes
/// BORROW: string constants; never deleted.
const char *const COMPRESSORS[][3] = {
    {".gz", "gunzip", "gzip"},
    {".Z", "uncompress", "compress"},
    {".bz", "bunzip", "bzip"},
    {".bz2", "bunzip2", "bzip2"}
};
const int NUMBER_OF_COMPRESSORS = 4;

/// BORROW: `isPipeRef`: valid during the call; never deleted here.
void
setPipeFlag(int *isPipeRef, bool pipe) {
    if ( isPipeRef != nullptr ) {
        *isPipeRef = pipe ? 1 : 0;
    }
}

/// BORROW: `fileNameRef`, `actionRef`: valid during the call; never deleted here.
void
reportOpenFailure(const char *fileNameRef, const char *actionRef) {
    Logger::reportMessage("FileUncompressWrapper", Logger::ERROR, "",
        java::String::format("Can't open file '%s' for %s", fileNameRef, actionRef));
}

/// BORROW: `fileNameRef`: valid during the call; never deleted here.
bool
isInvalidFileName(const char *fileNameRef) {
    return fileNameRef == nullptr || fileNameRef[0] == '\0' ||
        fileNameRef[std::strlen(fileNameRef) - 1] == '/';
}

/// BORROW: `textRef`, `suffixRef`: valid during the call; never deleted here.
bool
endsWith(const char *textRef, const char *suffixRef) {
    const size_t textLength = std::strlen(textRef);
    const size_t suffixLength = std::strlen(suffixRef);
    return suffixLength <= textLength &&
        std::strcmp(textRef + textLength - suffixLength, suffixRef) == 0;
}

// The text as one word of a POSIX shell, between single quotes
/// BORROW: `textRef`: valid during the call; never deleted here.
void
appendShellQuoted(java::StringBuilder &command, const char *textRef) {
    command.append('\'');
    /// BORROW: parameter `textRef`; valid in this function; never deleted here.
    for ( const char *cRef = textRef; *cRef != '\0'; cRef++ ) {
        if ( *cRef == '\'' ) {
            command.append("'\\''");
        } else {
            command.append(*cRef);
        }
    }
    command.append('\'');
}

// The shell command that reads or writes the file, if it is not opened
// directly
/// BORROW: `fileNameRef`: valid during the call; never deleted here.
bool
pipeCommand(const char *fileNameRef, StreamOpenMode openMode, java::String &command) {
    if ( fileNameRef[0] == '|' ) {
        command = java::String(fileNameRef + 1);
        return true;
    }
    for ( int i = 0; i < NUMBER_OF_COMPRESSORS; i++ ) {
        if ( endsWith(fileNameRef, COMPRESSORS[i][0]) ) {
            java::StringBuilder text;
            if ( openMode == StreamOpenMode::READ ) {
                text.append(COMPRESSORS[i][1]);
                text.append(" < ");
            } else {
                text.append(COMPRESSORS[i][2]);
                text.append(" > ");
            }
            appendShellQuoted(text, fileNameRef);
            command = text.toString();
            return true;
        }
    }
    return false;
}

/// OWN (return): new object; the caller deletes it.
java::InputStream *
openPipeInputStream(const java::String &command) {
    /// OWN: deleted in this function, returned to the caller.
    PipeInputStream *pipeStream = new PipeInputStream(command.c_str());
    if ( !pipeStream->isOpen() ) {
        delete pipeStream;
        return nullptr;
    }
    return pipeStream;
}

/// OWN (return): new object; the caller deletes it.
java::OutputStream *
openPipeOutputStream(const java::String &command) {
    /// OWN: deleted in this function, returned to the caller.
    PipeOutputStream *pipeStream = new PipeOutputStream(command.c_str());
    if ( !pipeStream->isOpen() ) {
        delete pipeStream;
        return nullptr;
    }
    return pipeStream;
}

} // namespace

java::InputStream *
FileUncompressWrapper::openInputStreamCompressWrapper(const char *fileNameRef, int *isPipeRef) {
    setPipeFlag(isPipeRef, false);
    if ( isInvalidFileName(fileNameRef) ) {
        return nullptr;
    }

    java::String command;
    const bool pipe = pipeCommand(fileNameRef, StreamOpenMode::READ, command);
    /// OWN: returned to the caller.
    java::InputStream *stream = nullptr;
    if ( pipe ) {
        stream = openPipeInputStream(command);
    } else {
        try {
            if ( java::File(fileNameRef).isFile() ) {
                stream = new java::FileInputStream(fileNameRef);
            }
        }
        catch ( const java::FileNotFoundException & ) {
            // Reported below
        }
    }

    if ( stream == nullptr ) {
        reportOpenFailure(fileNameRef, "reading");
        return nullptr;
    }
    setPipeFlag(isPipeRef, pipe);
    return stream;
}

java::OutputStream *
FileUncompressWrapper::openOutputStreamCompressWrapper(const char *fileNameRef, int *isPipeRef) {
    setPipeFlag(isPipeRef, false);
    if ( isInvalidFileName(fileNameRef) ) {
        return nullptr;
    }

    java::String command;
    const bool pipe = pipeCommand(fileNameRef, StreamOpenMode::WRITE, command);
    /// OWN: returned to the caller.
    java::OutputStream *stream = nullptr;
    if ( pipe ) {
        stream = openPipeOutputStream(command);
    } else {
        try {
            stream = new java::FileOutputStream(fileNameRef);
        }
        catch ( const java::FileNotFoundException & ) {
            // Reported below
        }
    }

    if ( stream == nullptr ) {
        reportOpenFailure(fileNameRef, "writing");
        return nullptr;
    }
    setPipeFlag(isPipeRef, pipe);
    return stream;
}

void
FileUncompressWrapper::closeInputStream(java::InputStream *stream) {
    if ( stream == nullptr ) {
        return;
    }
    stream->close();
    delete stream;
}

void
FileUncompressWrapper::closeOutputStream(java::OutputStream *stream) {
    if ( stream == nullptr ) {
        return;
    }
    stream->close();
    delete stream;
}
