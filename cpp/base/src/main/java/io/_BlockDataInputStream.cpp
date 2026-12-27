#include <cstring>

#include "java/io/ObjectStreamConstants.h"
#include "java/io/StreamCorruptedException.h"
#include "java/io/_BlockDataInputStream.h"
#include "java/lang/IllegalStateException.h"

namespace java {

_BlockDataInputStream::_BlockDataInputStream(InputStream *inputRef) :
    inputRef(inputRef), peeked(-1), buffer(), position(0), end(-1), unread(0), blockDataMode(false),
    resetFound(false)
{
}

_BlockDataInputStream::~_BlockDataInputStream() {
}

int
_BlockDataInputStream::peekRaw() {
    if ( peeked < 0 ) {
        peeked = inputRef->read();
    }
    return peeked;
}

int
_BlockDataInputStream::readRaw() {
    if ( peeked >= 0 ) {
        const int value = peeked;
        peeked = -1;
        return value;
    }
    return inputRef->read();
}

int
_BlockDataInputStream::readRaw(unsigned char *bufferRef, int offset, int length) {
    if ( length == 0 ) {
        return 0;
    }
    if ( peeked < 0 ) {
        return inputRef->read(bufferRef, offset, length);
    }
    bufferRef[offset] = static_cast<unsigned char>(readRaw());
    const int count = length > 1 ? inputRef->read(bufferRef, offset + 1, length - 1) : 0;
    return count >= 0 ? count + 1 : 1;
}

int
_BlockDataInputStream::availableRaw() {
    return inputRef->available() + (peeked >= 0 ? 1 : 0);
}

bool
_BlockDataInputStream::setBlockDataMode(bool newMode) {
    const bool oldMode = blockDataMode;
    if ( newMode == oldMode ) {
        return oldMode;
    }
    if ( newMode ) {
        position = 0;
        end = 0;
        unread = 0;
    } else if ( position < end ) {
        throw IllegalStateException("unread block data");
    }
    blockDataMode = newMode;
    return oldMode;
}

bool
_BlockDataInputStream::getBlockDataMode() const {
    return blockDataMode;
}

int
_BlockDataInputStream::currentBlockRemaining() const {
    return blockDataMode && end >= 0 ? end - position + unread : 0;
}

bool
_BlockDataInputStream::takeReset() {
    const bool wasFound = resetFound;
    resetFound = false;
    return wasFound;
}

/**
@return the size of the next block, -1 when there is no block, or HEADER_BLOCKED
when its header can not be read without waiting and `canBlock` is false
*/
int
_BlockDataInputStream::readBlockHeader(bool canBlock) {
    while ( true ) {
        const int available = canBlock ? 5 : availableRaw();
        if ( available == 0 ) {
            return HEADER_BLOCKED;
        }
        const int code = peekRaw();
        if ( code == ObjectStreamConstants::TC_RESET ) {
            readRaw();
            resetFound = true;
            continue;
        }
        if ( code != ObjectStreamConstants::TC_BLOCKDATA && code != ObjectStreamConstants::TC_BLOCKDATALONG ) {
            if ( code >= 0 && (code < ObjectStreamConstants::TC_BASE || code > ObjectStreamConstants::TC_MAX) ) {
                throw StreamCorruptedException(String::format("invalid type code: %02X", static_cast<unsigned int>(code)));
            }
            return -1;
        }
        const int size = code == ObjectStreamConstants::TC_BLOCKDATA ? 1 : 4;
        if ( available < 1 + size ) {
            return HEADER_BLOCKED;
        }
        readRaw();
        unsigned int length = 0;
        for ( int i = 0; i < size; i++ ) {
            const int value = readRaw();
            if ( value < 0 ) {
                throw StreamCorruptedException("unexpected EOF while reading block data header");
            }
            length = (length << 8) | static_cast<unsigned int>(value);
        }
        if ( static_cast<int>(length) < 0 ) {
            throw StreamCorruptedException(String("illegal block data header length: ") +
                String::valueOf(static_cast<int>(length)));
        }
        return static_cast<int>(length);
    }
}

void
_BlockDataInputStream::refill() {
    try {
        do {
            position = 0;
            if ( unread > 0 ) {
                const int count = readRaw(buffer, 0, unread < MAX_BLOCK_SIZE ? unread : MAX_BLOCK_SIZE);
                if ( count < 0 ) {
                    throw StreamCorruptedException("unexpected EOF in middle of data block");
                }
                end = count;
                unread -= count;
            } else {
                const int length = readBlockHeader(true);
                end = length >= 0 ? 0 : -1;
                unread = length >= 0 ? length : 0;
            }
        } while ( position == end );
    }
    catch ( const IOException & ) {
        position = 0;
        end = -1;
        unread = 0;
        throw;
    }
}

int
_BlockDataInputStream::peek() {
    if ( !blockDataMode ) {
        return peekRaw();
    }
    if ( position == end ) {
        refill();
    }
    return end >= 0 ? buffer[position] : -1;
}

int
_BlockDataInputStream::read() {
    if ( !blockDataMode ) {
        return readRaw();
    }
    const int value = peek();
    if ( value >= 0 ) {
        position++;
    }
    return value;
}

int
_BlockDataInputStream::read(unsigned char *bufferRef, int offset, int length) {
    if ( length == 0 ) {
        return 0;
    }
    if ( !blockDataMode ) {
        return readRaw(bufferRef, offset, length);
    }
    if ( peek() < 0 ) {
        return -1;
    }
    const int count = length < end - position ? length : end - position;
    std::memcpy(bufferRef + offset, buffer + position, static_cast<size_t>(count));
    position += count;
    return count;
}

int
_BlockDataInputStream::available() {
    if ( !blockDataMode ) {
        return availableRaw();
    }
    if ( position == end && unread == 0 ) {
        int length = readBlockHeader(false);
        while ( length == 0 ) {
            length = readBlockHeader(false);
        }
        if ( length == -1 ) {
            position = 0;
            end = -1;
        } else if ( length > 0 ) {
            position = 0;
            end = 0;
            unread = length;
        }
    }
    int waiting = 0;
    if ( unread > 0 ) {
        const int ready = availableRaw();
        waiting = ready < unread ? ready : unread;
    }
    return end >= 0 ? end - position + waiting : 0;
}

void
_BlockDataInputStream::close() {
    if ( blockDataMode ) {
        position = 0;
        end = -1;
        unread = 0;
    }
    inputRef->close();
}

void
_BlockDataInputStream::dispose() {
}

}
