#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/nio/channels/ClosedChannelException.h"
#include "java/nio/channels/FileChannel.h"
#include "java/nio/channels/_FileLockHold.h"

FileChannel::~FileChannel() {
    _dropLockHold();
}

void
FileChannel::_dropLockHold() {
    delete lockHold;
    lockHold = NULL;
}

BOOLEAN
FileChannel::isOpen() const {
    return streamRef != NULL;
}

long
FileChannel::position() {
    if ( streamRef == NULL ) {
        throw ClosedChannelException();
    }
    const long here = ftell(streamRef);
    if ( here < 0 ) {
        throw IOException("Illegal seek");
    }
    return here;
}

FileChannel *
FileChannel::position(long newPosition) {
    if ( streamRef == NULL ) {
        throw ClosedChannelException();
    }
    if ( newPosition < 0 ) {
        throw IllegalArgumentException("Negative position");
    }
    if ( fseek(streamRef, newPosition, SEEK_SET) != 0 ) {
        throw IOException("Illegal seek");
    }
    return this;
}

long
FileChannel::size() {
    const long here = position();
    if ( fseek(streamRef, 0, SEEK_END) != 0 ) {
        throw IOException("Illegal seek");
    }
    const long end = ftell(streamRef);
    fseek(streamRef, here, SEEK_SET);
    if ( end < 0 ) {
        throw IOException("Illegal seek");
    }
    return end;
}
