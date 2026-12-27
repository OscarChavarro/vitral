#include <cstring>

#include "java/io/ObjectStreamConstants.h"
#include "java/io/_BlockDataOutputStream.h"

namespace java {

_BlockDataOutputStream::_BlockDataOutputStream(OutputStream *outputRef) :
    outputRef(outputRef), buffer(), position(0), blockDataMode(false)
{
}

_BlockDataOutputStream::~_BlockDataOutputStream() {
}

bool
_BlockDataOutputStream::setBlockDataMode(bool newMode) {
    const bool oldMode = blockDataMode;
    if ( newMode != oldMode ) {
        drain();
        blockDataMode = newMode;
    }
    return oldMode;
}

void
_BlockDataOutputStream::write(int value) {
    if ( position >= MAX_BLOCK_SIZE ) {
        drain();
    }
    buffer[position++] = static_cast<unsigned char>(value & 0xFF);
}

void
_BlockDataOutputStream::write(const unsigned char *bufferRef, int offset, int length) {
    int done = 0;
    while ( done < length ) {
        if ( position >= MAX_BLOCK_SIZE ) {
            drain();
        }
        const int room = MAX_BLOCK_SIZE - position;
        const int size = length - done < room ? length - done : room;
        std::memcpy(buffer + position, bufferRef + offset + done, static_cast<size_t>(size));
        position += size;
        done += size;
    }
}

void
_BlockDataOutputStream::drain() {
    if ( position == 0 ) {
        return;
    }
    if ( blockDataMode && position <= 0xFF ) {
        outputRef->write(ObjectStreamConstants::TC_BLOCKDATA);
        outputRef->write(position);
    } else if ( blockDataMode ) {
        outputRef->write(ObjectStreamConstants::TC_BLOCKDATALONG);
        for ( int shift = 24; shift >= 0; shift -= 8 ) {
            outputRef->write((position >> shift) & 0xFF);
        }
    }
    outputRef->write(buffer, 0, position);
    position = 0;
}

void
_BlockDataOutputStream::flush() {
    drain();
    outputRef->flush();
}

void
_BlockDataOutputStream::close() {
    flush();
    outputRef->close();
}

}
