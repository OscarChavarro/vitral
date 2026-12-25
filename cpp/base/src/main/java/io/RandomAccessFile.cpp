#include <cstdio>
#include <cstring>

#include <unistd.h>

#include "java/io/IOException.h"
#include "java/io/RandomAccessFile.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
namespace java {

RandomAccessFile::RandomAccessFile(const String &name, const String &mode):
    stream(nullptr), writable(false), lastOperation(0)
{
    if ( mode.equals("r") ) {
        if ( !name.isEmpty() ) {
            stream = std::fopen(name.c_str(), "rb");
        }
    }
    else if ( mode.equals("rw") ) {
        writable = true;
        if ( !name.isEmpty() ) {
            stream = std::fopen(name.c_str(), "r+b");
            if ( stream == nullptr ) {
                stream = std::fopen(name.c_str(), "w+b");
            }
        }
    }
    else {
        throw IllegalArgumentException("Illegal mode \"" + mode + "\" must be one of \"r\" or \"rw\"");
    }
    fd.setValid(stream != nullptr);
    channel.setStream(stream);
}

RandomAccessFile::~RandomAccessFile() {
    if ( stream != nullptr ) {
        std::fclose(stream);
        stream = nullptr;
    }
}

FILE *
RandomAccessFile::openStream() {
    if ( stream == nullptr ) {
        throw IOException("Stream Closed");
    }
    return stream;
}

// Operations: 0 = none or positioned, 1 = read, 2 = write
void
RandomAccessFile::switchTo(int operation) {
    if ( lastOperation != 0 && lastOperation != operation ) {
        std::fseek(stream, 0, SEEK_CUR);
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
    const int c = std::fgetc(fileRef);
    if ( c == EOF ) {
        if ( std::ferror(fileRef) ) {
            std::clearerr(fileRef);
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
    if ( bufferRef == nullptr || offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length == 0 ) {
        return 0;
    }
    switchTo(1);
    const size_t n = std::fread(bufferRef + offset, 1, static_cast<size_t>(length), fileRef);
    if ( n < static_cast<size_t>(length) && std::ferror(fileRef) ) {
        std::clearerr(fileRef);
        throw IOException("Read error");
    }
    return n == 0 ? -1 : static_cast<int>(n);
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
    return static_cast<int>(target - start);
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
    if ( std::fputc(static_cast<unsigned char>(value & 0xff), fileRef) == EOF ) {
        std::clearerr(fileRef);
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
    if ( bufferRef == nullptr || offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length == 0 ) {
        return;
    }
    switchTo(2);
    if ( std::fwrite(bufferRef + offset, 1, static_cast<size_t>(length), fileRef) != static_cast<size_t>(length) ) {
        std::clearerr(fileRef);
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
    if ( std::fflush(fileRef) != 0
         || ftruncate(fileno(fileRef), static_cast<off_t>(newLength)) != 0 ) {
        std::clearerr(fileRef);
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
    if ( fileRef == nullptr ) {
        return;
    }
    stream = nullptr;
    channel.setStream(nullptr);
    fd.setValid(false);
    if ( std::fclose(fileRef) != 0 ) {
        throw IOException("Close failed");
    }
}

}
