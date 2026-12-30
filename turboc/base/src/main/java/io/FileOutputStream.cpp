#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/io/_FileOpener.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/NullPointerException.h"

const Class FileOutputStream::CLASS = { "FileOutputStream", &OutputStream::CLASS };

const Class *
FileOutputStream::getClass() const {
    return &CLASS;
}

FileOutputStream::FileOutputStream(const char *fileNameRef):
    ownedStream(NULL), streamRef(NULL)
{
    if ( fileNameRef == NULL ) {
        throw NullPointerException();
    }
    ownedStream = _FileOpener::open(fileNameRef, "wb");
    streamRef = ownedStream;
    fd.setValid(streamRef != NULL);
    channel.setStream(streamRef);
}

FileOutputStream::FileOutputStream(FILE *openStreamRef):
    ownedStream(NULL), streamRef(openStreamRef)
{
    fd.setValid(streamRef != NULL);
    channel.setStream(streamRef);
}

FileOutputStream::~FileOutputStream() {
    closeStream();
}

void
FileOutputStream::write(int value) {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( fileHandleRef == NULL ) {
#ifndef VSDK_WITHOUT_EXCEPTIONS
        throw IOException("Stream Closed");
#else
        return;
#endif
    }
    if ( fputc(((unsigned char)(value & 0xFF)), fileHandleRef) == EOF ) {
        clearerr(fileHandleRef);
        throw IOException("Write error");
    }
}

void
FileOutputStream::write(const unsigned char *bufferRef, int offset, int length) {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( bufferRef == NULL ) {
        throw NullPointerException();
    }
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length == 0 ) {
        return;
    }
    if ( fileHandleRef == NULL ) {
#ifndef VSDK_WITHOUT_EXCEPTIONS
        throw IOException("Stream Closed");
#else
        return;
#endif
    }
    if ( fwrite(bufferRef + offset, 1, ((size_t)(length)), fileHandleRef) != ((size_t)(length)) ) {
        clearerr(fileHandleRef);
        throw IOException("Write error");
    }
}

void
FileOutputStream::flush() {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( fileHandleRef == NULL ) {
        return;
    }
    if ( fflush(fileHandleRef) != 0 ) {
        clearerr(fileHandleRef);
        throw IOException("Write error");
    }
}

/**
Closes the stream without throwing, so that the destructor also works where
a `throw` ends the program (VSDK_WITHOUT_EXCEPTIONS).
@return false if its last bytes could not be written
*/
BOOLEAN
FileOutputStream::closeStream() {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( fileHandleRef == NULL ) {
        return TRUE;
    }
    /// OWN: the C stream to close, null when it is of the caller; closed in this function.
    FILE *closingOwned = ownedStream;
    ownedStream = NULL;
    streamRef = NULL;
    // Before the channel, which releases the lock of the file
    BOOLEAN isWritten = fflush(fileHandleRef) == 0;
    channel.setStream(NULL);
    fd.setValid(FALSE);
    if ( closingOwned != NULL ) {
        isWritten = fclose(closingOwned) == 0 && isWritten;
    }
    else if ( !isWritten ) {
        clearerr(fileHandleRef);
    }
    return isWritten;
}

void
FileOutputStream::close() {
    if ( !closeStream() ) {
        throw IOException("Write error");
    }
}

void
FileOutputStream::dispose() {
    closeStream();
}

FileDescriptor &
FileOutputStream::getFD() {
    return fd;
}

FileChannel *
FileOutputStream::getChannel() {
    return &channel;
}
