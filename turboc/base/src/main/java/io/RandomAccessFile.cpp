#include <stdio.h>
#include <string.h>

#ifdef __TURBOC__
#include <io.h>
#else
#include <sys/types.h>
#include <unistd.h>
#endif

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/io/IOException.h"
#include "java/io/RandomAccessFile.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"

RandomAccessFile::RandomAccessFile(const String &name, const String &mode):
    stream(NULL), writable(FALSE), lastOperation(0)
{
    const String platformName = File::toPlatformName(name);
    if ( mode.equals("r") ) {
        if ( !name.isEmpty() ) {
            stream = fopen(platformName.c_str(), "rb");
        }
    }
    else if ( mode.equals("rw") ) {
        writable = TRUE;
        if ( !name.isEmpty() ) {
            stream = fopen(platformName.c_str(), "r+b");
            if ( stream == NULL ) {
                stream = fopen(platformName.c_str(), "w+b");
            }
        }
    }
    else {
        throw IllegalArgumentException("Illegal mode \"" + mode + "\" must be one of \"r\" or \"rw\"");
    }
    fd.setValid(stream != NULL);
    channel.setStream(stream);
}

RandomAccessFile::~RandomAccessFile() {
    if ( stream != NULL ) {
        fclose(stream);
        stream = NULL;
    }
}

FILE *
RandomAccessFile::openStream() {
    if ( stream == NULL ) {
        throw IOException("Stream Closed");
    }
    return stream;
}

// Operations: 0 = none or positioned, 1 = read, 2 = write
void
RandomAccessFile::switchTo(int operation) {
    if ( lastOperation != 0 && lastOperation != operation ) {
        fseek(stream, 0, SEEK_CUR);
    }
    lastOperation = operation;
}

FileDescriptor &
RandomAccessFile::getFD() {
    return fd;
}

FileChannel *
RandomAccessFile::getChannel() {
    // The channel moves the stream: the next read or write starts fresh
    lastOperation = 0;
    return &channel;
}

int
RandomAccessFile::read() {
    /// BORROW: result of `RandomAccessFile::openStream`; valid in this function; never deleted
    /// here.
    FILE *fileRef = openStream();
    switchTo(1);
    const int c = fgetc(fileRef);
    if ( c == EOF ) {
        if ( ferror(fileRef) ) {
            clearerr(fileRef);
            throw IOException("Read error");
        }
        return -1;
    }
    return c;
}

int
RandomAccessFile::read(unsigned char *bufferRef, int offset, int length) {
    /// BORROW: result of `RandomAccessFile::openStream`; valid in this function; never deleted
    /// here.
    FILE *fileRef = openStream();
    if ( bufferRef == NULL || offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length == 0 ) {
        return 0;
    }
    switchTo(1);
    const size_t n = fread(bufferRef + offset, 1, ((size_t)(length)), fileRef);
    if ( n < ((size_t)(length)) && ferror(fileRef) ) {
        clearerr(fileRef);
        throw IOException("Read error");
    }
    return n == 0 ? -1 : ((int)(n));
}

int
RandomAccessFile::skipBytes(int count) {
    if ( count <= 0 ) {
        return 0;
    }
    const long start = getFilePointer();
    const long end = length();
    long target = start + count;
    if ( target > end ) {
        target = end;
    }
    seek(target);
    return ((int)(target - start));
}

void
RandomAccessFile::write(int value) {
    /// BORROW: result of `RandomAccessFile::openStream`; valid in this function; never deleted
    /// here.
    FILE *fileRef = openStream();
    if ( !writable ) {
        throw IOException("Bad file descriptor");
    }
    switchTo(2);
    if ( fputc(((unsigned char)(value & 0xff)), fileRef) == EOF ) {
        clearerr(fileRef);
        throw IOException("Write error");
    }
}

void
RandomAccessFile::write(const unsigned char *bufferRef, int offset, int length) {
    /// BORROW: result of `RandomAccessFile::openStream`; valid in this function; never deleted
    /// here.
    FILE *fileRef = openStream();
    if ( !writable ) {
        throw IOException("Bad file descriptor");
    }
    if ( bufferRef == NULL || offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length == 0 ) {
        return;
    }
    switchTo(2);
    if ( fwrite(bufferRef + offset, 1, ((size_t)(length)), fileRef) != ((size_t)(length)) ) {
        clearerr(fileRef);
        throw IOException("Write error");
    }
}

long
RandomAccessFile::getFilePointer() {
    openStream();
    return channel.position();
}

void
RandomAccessFile::seek(long newPosition) {
    openStream();
    if ( newPosition < 0 ) {
        throw IOException("Negative seek offset");
    }
    lastOperation = 0;
    channel.position(newPosition);
}

long
RandomAccessFile::length() {
    openStream();
    return channel.size();
}

void
RandomAccessFile::setLength(long newLength) {
    /// BORROW: result of `RandomAccessFile::openStream`; valid in this function; never deleted
    /// here.
    FILE *fileRef = openStream();
    if ( !writable ) {
        throw IOException("Bad file descriptor");
    }
    if ( newLength < 0 ) {
        throw IOException("Negative length");
    }
#ifdef __TURBOC__
    BOOLEAN truncated = fflush(fileRef) == 0 &&
        chsize(fileno(fileRef), newLength) == 0;
#else
    BOOLEAN truncated = fflush(fileRef) == 0 &&
        ftruncate(fileno(fileRef), ((off_t)(newLength))) == 0;
#endif
    if ( !truncated ) {
        clearerr(fileRef);
        throw IOException("Truncation failed");
    }
    if ( getFilePointer() > newLength ) {
        seek(newLength);
    }
}

void
RandomAccessFile::close() {
    /// BORROW: `stream`; valid in this function; never deleted here.
    FILE *fileRef = stream;
    if ( fileRef == NULL ) {
        return;
    }
    stream = NULL;
    channel.setStream(NULL);
    fd.setValid(FALSE);
    if ( fclose(fileRef) != 0 ) {
        throw IOException("Close failed");
    }
}
