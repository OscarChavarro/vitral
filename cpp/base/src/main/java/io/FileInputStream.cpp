#include <cstdio>

#include "java/io/FileInputStream.h"
#include "java/io/IOException.h"
namespace java {

FileInputStream::FileInputStream(const char *fileNameRef):
    stream(nullptr)
{
    if ( fileNameRef != nullptr && fileNameRef[0] != '\0' ) {
        stream = std::fopen(fileNameRef, "rb");
    }
    fd.setValid(stream != nullptr);
    channel.setStream(stream);
}

FileInputStream::~FileInputStream() {
    dispose();
}

int
FileInputStream::read() {
    /// BORROW: `stream`; valid in this function; never deleted here.
    FILE *fileHandleRef = stream;
    if ( fileHandleRef == nullptr ) {
        return -1;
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
    /// BORROW: `stream`; valid in this function; never deleted here.
    FILE *fileHandleRef = stream;
    if ( fileHandleRef == nullptr ) {
        return -1;
    }
    if ( bufferRef == nullptr || offset < 0 || length < 0 ) {
        return -1;
    }
    if ( length == 0 ) {
        return 0;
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
    /// BORROW: `stream`; valid in this function; never deleted here.
    FILE *fileHandleRef = stream;
    if ( fileHandleRef == nullptr ) {
        return;
    }
    stream = nullptr;
    channel.setStream(nullptr);
    fd.setValid(false);
    std::fclose(fileHandleRef);
}

void
FileInputStream::dispose() {
    close();
}

long
FileInputStream::skip(long count) {
    if ( stream == nullptr ) {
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
    if ( stream == nullptr ) {
        return 0;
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
