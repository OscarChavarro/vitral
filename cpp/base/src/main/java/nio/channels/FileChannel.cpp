#include <cstdio>

#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/nio/channels/FileChannel.h"

namespace java {

bool
FileChannel::isOpen() const {
    return streamRef != nullptr;
}

long
FileChannel::position() {
    if ( streamRef == nullptr ) {
        throw IOException("Stream Closed");
    }
    const long here = std::ftell(streamRef);
    if ( here < 0 ) {
        throw IOException("Illegal seek");
    }
    return here;
}

FileChannel *
FileChannel::position(long newPosition) {
    if ( newPosition < 0 ) {
        throw IllegalArgumentException("Negative position");
    }
    if ( streamRef == nullptr ) {
        throw IOException("Stream Closed");
    }
    if ( std::fseek(streamRef, newPosition, SEEK_SET) != 0 ) {
        throw IOException("Illegal seek");
    }
    return this;
}

long
FileChannel::size() {
    const long here = position();
    if ( std::fseek(streamRef, 0, SEEK_END) != 0 ) {
        throw IOException("Illegal seek");
    }
    const long end = std::ftell(streamRef);
    std::fseek(streamRef, here, SEEK_SET);
    if ( end < 0 ) {
        throw IOException("Illegal seek");
    }
    return end;
}

}
