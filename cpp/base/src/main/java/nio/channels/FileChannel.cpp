#include <cstdio>

#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/nio/channels/ClosedChannelException.h"
#include "java/nio/channels/FileChannel.h"
#include "java/nio/channels/_FileLockHold.h"

namespace java {

FileChannel::~FileChannel() {
    _dropLockHold();
}

void
FileChannel::_dropLockHold() {
    delete lockHold;
    lockHold = nullptr;
}

bool
FileChannel::isOpen() const {
    return streamRef != nullptr;
}

long
FileChannel::position() {
    if ( streamRef == nullptr ) {
        throw ClosedChannelException();
    }
    const long here = std::ftell(streamRef);
    if ( here < 0 ) {
        throw IOException("Illegal seek");
    }
    return here;
}

FileChannel *
FileChannel::position(long newPosition) {
    if ( streamRef == nullptr ) {
        throw ClosedChannelException();
    }
    if ( newPosition < 0 ) {
        throw IllegalArgumentException("Negative position");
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
