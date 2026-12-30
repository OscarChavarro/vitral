#include <cstdio>

#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/io/_FileOpener.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/NullPointerException.h"
namespace java {

FileOutputStream::FileOutputStream(const char *fileNameRef):
    ownedStream(nullptr), streamRef(nullptr)
{
    if ( fileNameRef == nullptr ) {
        throw NullPointerException();
    }
    ownedStream = _FileOpener::open(fileNameRef, "wb");
    streamRef = ownedStream;
    fd.setValid(true);
    channel.setStream(streamRef);
}

FileOutputStream::FileOutputStream(FILE *openStreamRef):
    ownedStream(nullptr), streamRef(openStreamRef)
{
    fd.setValid(streamRef != nullptr);
    channel.setStream(streamRef);
}

FileOutputStream::~FileOutputStream() {
    closeQuietly();
}

void
FileOutputStream::write(int value) {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( fileHandleRef == nullptr ) {
        throw IOException("Stream Closed");
    }
    if ( fputc(static_cast<unsigned char>(value & 0xFF), fileHandleRef) == EOF ) {
        std::clearerr(fileHandleRef);
        throw IOException("Write error");
    }
}

void
FileOutputStream::write(const unsigned char *bufferRef, int offset, int length) {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( bufferRef == nullptr ) {
        throw NullPointerException();
    }
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length == 0 ) {
        return;
    }
    if ( fileHandleRef == nullptr ) {
        throw IOException("Stream Closed");
    }
    if ( fwrite(bufferRef + offset, 1, static_cast<size_t>(length), fileHandleRef) != static_cast<size_t>(length) ) {
        std::clearerr(fileHandleRef);
        throw IOException("Write error");
    }
}

void
FileOutputStream::flush() {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( fileHandleRef == nullptr ) {
        return;
    }
    if ( fflush(fileHandleRef) != 0 ) {
        std::clearerr(fileHandleRef);
        throw IOException("Write error");
    }
}

void
FileOutputStream::close() {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( fileHandleRef == nullptr ) {
        return;
    }
    /// OWN: the C stream to close, null when it is of the caller; closed in this function.
    FILE *closingOwned = ownedStream;
    ownedStream = nullptr;
    streamRef = nullptr;
    // Before the channel, which releases the lock of the file
    bool isWritten = std::fflush(fileHandleRef) == 0;
    channel.setStream(nullptr);
    fd.setValid(false);
    if ( closingOwned != nullptr ) {
        isWritten = std::fclose(closingOwned) == 0 && isWritten;
    }
    else if ( !isWritten ) {
        std::clearerr(fileHandleRef);
    }
    if ( !isWritten ) {
        throw IOException("Write error");
    }
}

void
FileOutputStream::closeQuietly() {
    try {
        close();
    }
    catch ( const IOException & ) {
    }
}

void
FileOutputStream::dispose() {
    closeQuietly();
}

FileDescriptor &
FileOutputStream::getFD() {
    return fd;
}

FileChannel *
FileOutputStream::getChannel() {
    return &channel;
}

}
