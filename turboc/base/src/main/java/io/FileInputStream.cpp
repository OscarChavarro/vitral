#include <limits.h>
#include <stdio.h>
#ifndef __TURBOC__
#include <sys/ioctl.h>
#include <unistd.h>
#endif
#ifdef __sgi
// FIONREAD
#include <sys/filio.h>
#endif

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/FileInputStream.h"
#include "java/io/IOException.h"
#include "java/io/_FileOpener.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/NullPointerException.h"

const Class FileInputStream::CLASS = { "FileInputStream", &InputStream::CLASS };

const Class *
FileInputStream::getClass() const {
    return &CLASS;
}

FileInputStream::FileInputStream(const char *fileNameRef):
    ownedStream(NULL),
    streamRef(NULL)
{
    if ( fileNameRef == NULL ) {
        throw NullPointerException();
    }
    ownedStream = _FileOpener::open(fileNameRef, "rb");
    streamRef = ownedStream;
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
#ifndef VSDK_WITHOUT_EXCEPTIONS
        throw IOException("Stream Closed");
#else
        return -1;
#endif
    }
    const int c = fgetc(fileHandleRef);
    if ( c == EOF && ferror(fileHandleRef) ) {
        clearerr(fileHandleRef);
        throw IOException("Read error");
    }
    if ( c == EOF ) {
        // As in Java, the end is not remembered: a terminal may give more
        clearerr(fileHandleRef);
    }
    return c;
}

int
FileInputStream::read(unsigned char *bufferRef, int offset, int length) {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( bufferRef == NULL ) {
        throw NullPointerException();
    }
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length == 0 ) {
        return 0;
    }
    if ( fileHandleRef == NULL ) {
#ifndef VSDK_WITHOUT_EXCEPTIONS
        throw IOException("Stream Closed");
#else
        return -1;
#endif
    }
    const int readCount = ((int)(fread(&bufferRef[offset], 1, ((size_t)(length)), fileHandleRef)));
    if ( readCount < length && ferror(fileHandleRef) ) {
        clearerr(fileHandleRef);
        throw IOException("Read error");
    }
    if ( readCount == 0 && feof(fileHandleRef) ) {
        clearerr(fileHandleRef);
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
#ifndef VSDK_WITHOUT_EXCEPTIONS
        throw IOException("Stream Closed");
#else
        return 0;
#endif
    }
    const long here = channel.position();
    if ( here + count < 0 ) {
        throw IOException("Negative seek offset");
    }
    channel.position(here + count);
    return count;
}

int
FileInputStream::availableWithoutPosition() const {
#ifdef FIONREAD
    int waiting = 0;
    if ( ioctl(fileno(streamRef), FIONREAD, &waiting) == 0 ) {
        // The C library may have read some of them already
#if defined(__GLIBC__) || defined(_IO_STDIO_H)
        waiting += ((int)(streamRef->_IO_read_end - streamRef->_IO_read_ptr));
#elif defined(__APPLE__)
        waiting += streamRef->_r > 0 ? streamRef->_r : 0;
#elif defined(__sgi)
        waiting += streamRef->_cnt > 0 ? streamRef->_cnt : 0;
#endif
        return waiting;
    }
#endif
#ifndef VSDK_WITHOUT_EXCEPTIONS
    throw IOException("Illegal seek");
#else
    return 0;
#endif
}

int
FileInputStream::available() {
    if ( streamRef == NULL ) {
#ifndef VSDK_WITHOUT_EXCEPTIONS
        throw IOException("Stream Closed");
#else
        return 0;
#endif
    }
    if ( ftell(streamRef) < 0 ) {
        return availableWithoutPosition();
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
