#include <limits.h>
#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/IOException.h"

const Class FileInputStream::CLASS = { "FileInputStream", &InputStream::CLASS };

const Class *
FileInputStream::getClass() const {
    return &CLASS;
}

FileInputStream::FileInputStream(const char *fileNameRef):
    ownedStream(NULL),
    streamRef(NULL)
{
    if ( fileNameRef != NULL && fileNameRef[0] != '\0' ) {
        const String platformName = File::toPlatformName(fileNameRef);
        ownedStream = fopen(platformName.c_str(), "rb");
        streamRef = ownedStream;
    }
    fd.setValid(streamRef != NULL);
    channel.setStream(streamRef);
}

FileInputStream::FileInputStream(FILE *openStreamRef):
    ownedStream(NULL),
    streamRef(openStreamRef)
{
    fd.setValid(streamRef != NULL);
    channel.setStream(streamRef);
}

FileInputStream::~FileInputStream() {
    dispose();
}

int
FileInputStream::read() {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( fileHandleRef == NULL ) {
        return -1;
    }
    const int c = fgetc(fileHandleRef);
    if ( c == EOF && ferror(fileHandleRef) ) {
        clearerr(fileHandleRef);
        throw IOException("Read error");
    }
    return c;
}

int
FileInputStream::read(unsigned char *bufferRef, int offset, int length) {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( fileHandleRef == NULL ) {
        return -1;
    }
    if ( bufferRef == NULL || offset < 0 || length < 0 ) {
        return -1;
    }
    if ( length == 0 ) {
        return 0;
    }
    const int readCount = ((int)(fread(&bufferRef[offset], 1, ((size_t)(length)), fileHandleRef)));
    if ( readCount < length && ferror(fileHandleRef) ) {
        clearerr(fileHandleRef);
        throw IOException("Read error");
    }
    if ( readCount == 0 && feof(fileHandleRef) ) {
        return -1;
    }
    return readCount;
}

void
FileInputStream::close() {
    if ( streamRef == NULL ) {
        return;
    }
    streamRef = NULL;
    channel.setStream(NULL);
    fd.setValid(FALSE);
    if ( ownedStream != NULL ) {
        /// OWN: closed in this function.
        FILE *closing = ownedStream;
        ownedStream = NULL;
        fclose(closing);
    }
}

void
FileInputStream::dispose() {
    close();
}

long
FileInputStream::skip(long count) {
    if ( streamRef == NULL ) {
        return 0;
    }
    const long here = channel.position();
    if ( here + count < 0 ) {
        throw IOException("Negative seek offset");
    }
    channel.position(here + count);
    return count;
}

int
FileInputStream::available() {
    if ( streamRef == NULL ) {
        return 0;
    }
    const long here = channel.position();
    const long end = channel.size();
    if ( end <= here ) {
        return 0;
    }
    const long left = end - here;
    return left > ((long)(INT_MAX)) ? INT_MAX : ((int)(left));
}

FileDescriptor &
FileInputStream::getFD() {
    return fd;
}

FileChannel *
FileInputStream::getChannel() {
    return &channel;
}
