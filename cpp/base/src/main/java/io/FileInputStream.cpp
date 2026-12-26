#include <cstdio>

#include "java/io/FileInputStream.h"
#include "java/io/IOException.h"
#include "java/io/_FileOpener.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/NullPointerException.h"
namespace java {

FileInputStream::FileInputStream(const char *fileNameRef):
    ownedStream(nullptr),
    streamRef(nullptr)
{
    if ( fileNameRef == nullptr ) {
        throw NullPointerException();
    }
    ownedStream = _FileOpener::open(fileNameRef, "rb");
    streamRef = ownedStream;
    fd.setValid(true);
    channel.setStream(streamRef);
}

FileInputStream::FileInputStream(FILE *openStreamRef):
    ownedStream(nullptr),
    streamRef(openStreamRef)
{
    fd.setValid(streamRef != nullptr);
    channel.setStream(streamRef);
}

FileInputStream::~FileInputStream() {
    dispose();
}

int
FileInputStream::read() {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( fileHandleRef == nullptr ) {
        throw IOException("Stream Closed");
    }
    const int c = fgetc(fileHandleRef);
    if ( c == EOF && std::ferror(fileHandleRef) ) {
        std::clearerr(fileHandleRef);
        throw IOException("Read error");
    }
    return c;
}

int
FileInputStream::read(unsigned char *bufferRef, int offset, int length) {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( bufferRef == nullptr ) {
        throw NullPointerException();
    }
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length == 0 ) {
        return 0;
    }
    if ( fileHandleRef == nullptr ) {
        throw IOException("Stream Closed");
    }
    const int readCount = static_cast<int>(fread(&bufferRef[offset], 1, static_cast<std::size_t>(length), fileHandleRef));
    if ( readCount < length && std::ferror(fileHandleRef) ) {
        std::clearerr(fileHandleRef);
        throw IOException("Read error");
    }
    if ( readCount == 0 && feof(fileHandleRef) ) {
        return -1;
    }
    return readCount;
}

void
FileInputStream::close() {
    if ( streamRef == nullptr ) {
        return;
    }
    streamRef = nullptr;
    channel.setStream(nullptr);
    fd.setValid(false);
    if ( ownedStream != nullptr ) {
        /// OWN: closed in this function.
        FILE *closing = ownedStream;
        ownedStream = nullptr;
        std::fclose(closing);
    }
}

void
FileInputStream::dispose() {
    close();
}

long
FileInputStream::skip(long count) {
    if ( streamRef == nullptr ) {
        throw IOException("Stream Closed");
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
    if ( streamRef == nullptr ) {
        throw IOException("Stream Closed");
    }
    const long here = channel.position();
    const long end = channel.size();
    if ( end <= here ) {
        return 0;
    }
    const long left = end - here;
    return left > 0x7fffffffL ? 0x7fffffff : static_cast<int>(left);
}

FileDescriptor &
FileInputStream::getFD() {
    return fd;
}

FileChannel *
FileInputStream::getChannel() {
    return &channel;
}

}
