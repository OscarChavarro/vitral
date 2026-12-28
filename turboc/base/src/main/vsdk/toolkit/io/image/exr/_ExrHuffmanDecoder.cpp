#include "vsdk/toolkit/io/image/exr/_ExrHuffmanDecoder.h"

#include "java/util/ArrayList.txx"


const long _ExrHuffmanDecoder::SYMBOL_COUNT = 65537L;

_ExrHuffmanDecoder::_ExrHuffmanDecoder():
    bytesRef(NULL),
    bitCount(0),
    place(0),
    lengths(SYMBOL_COUNT),
    symbols(SYMBOL_COUNT),
    firstCodes(),
    counts(),
    starts(),
    table(1 << TABLE_BITS)
{
    for ( long i = 0; i < SYMBOL_COUNT; i++ ) {
        lengths.add(0);
        symbols.add(0);
    }
    for ( int slot = 0; slot < 1 << TABLE_BITS; slot++ ) {
        table.add(0);
    }
}

long
_ExrHuffmanDecoder::decodeNumber(const unsigned char *numberRef)
{
    const unsigned long number = static_cast<unsigned long>(numberRef[0]) |
        static_cast<unsigned long>(numberRef[1]) << 8 | static_cast<unsigned long>(numberRef[2]) << 16 |
        static_cast<unsigned long>(numberRef[3]) << 24;
    return number > 0x7fffffffU ? -1 : static_cast<long>(number);
}

/// PRE: `count` is from 1 to 24
unsigned long
_ExrHuffmanDecoder::peekBits(int count) const
{
    const long byteCount = (bitCount + 7) / 8;
    const long first = place / 8;
    unsigned long bits = 0;
    for ( long i = first; i < first + 4; i++ ) {
        bits = bits << 8 | (i < byteCount ? bytesRef[i] : 0U);
    }
    return (bits << (place % 8) & 0xffffffffUL) >> (32 - count);
}

BOOLEAN
_ExrHuffmanDecoder::readLengths(long first, long last)
{
    for ( long i = 0; i < SYMBOL_COUNT; i++ ) {
        lengths.set(i, 0);
    }
    long symbol = first;
    while ( symbol <= last ) {
        const int length = static_cast<int>(peekBits(LENGTH_BITS));
        place += LENGTH_BITS;
        if ( length >= SHORT_RUN ) {
            symbol += length - SHORT_RUN + 2;
            if ( length == LONG_RUN ) {
                symbol += static_cast<int>(peekBits(RUN_BITS));
                place += RUN_BITS;
            }
        } else {
            lengths.set(symbol, static_cast<unsigned char>(length));
            symbol++;
        }
        if ( place > bitCount || symbol > last + 1 ) {
            return FALSE;
        }
    }
    // The codes start in a byte of their own
    place = (place + 7) / 8 * 8;
    return TRUE;
}

/// The code of each symbol is the one before it among those of its length, plus 1; the longest ones start at 0
void
_ExrHuffmanDecoder::makeCodes()
{
    for ( int index = 0; index <= LARGEST_LENGTH; index++ ) {
        counts[index] = 0;
    }
    for ( long i = 0; i < SYMBOL_COUNT; i++ ) {
        counts[lengths.get(i)]++;
    }
    counts[0] = 0;
    unsigned long code = 0;
    for ( int len = LARGEST_LENGTH; len > 0; len-- ) {
        firstCodes[len] = code;
        code = (code + static_cast<unsigned long>(counts[len])) >> 1;
    }
    long start = 0;
    long next[LARGEST_LENGTH + 1];
    for ( int pos = 0; pos <= LARGEST_LENGTH; pos++ ) {
        starts[pos] = start;
        next[pos] = start;
        start += counts[pos];
    }
    for ( int slot = 0; slot < 1 << TABLE_BITS; slot++ ) {
        table.set(slot, 0);
    }
    for ( long symbol = 0; symbol < SYMBOL_COUNT; symbol++ ) {
        const int length = lengths.get(symbol);
        if ( length == 0 ) {
            continue;
        }
        const unsigned long symbolCode =
            firstCodes[length] + static_cast<unsigned long>(next[length] - starts[length]);
        symbols.set(next[length]++, symbol);
        if ( length <= TABLE_BITS && symbolCode < 1UL << length ) {
            const int first = static_cast<int>(symbolCode) << (TABLE_BITS - length);
            for ( int j = 0; j < 1 << (TABLE_BITS - length); j++ ) {
                table.set(first + j, symbol << LENGTH_BITS | length);
            }
        }
    }
}

long
_ExrHuffmanDecoder::readSymbol()
{
    const long found = table.get(static_cast<long>(peekBits(TABLE_BITS)));
    if ( found != 0 ) {
        place += found & ((1 << LENGTH_BITS) - 1);
        return found >> LENGTH_BITS;
    }
    unsigned long code = 0;
    for ( int length = 1; length <= LARGEST_LENGTH; length++ ) {
        if ( code > 65537UL ) return -1;
        code = code << 1 | peekBits(1);
        place++;
        if ( code >= firstCodes[length] &&
            code - firstCodes[length] < static_cast<unsigned long>(counts[length]) ) {
            return symbols.get(starts[length] + static_cast<long>(code - firstCodes[length]));
        }
    }
    return -1;
}

BOOLEAN
_ExrHuffmanDecoder::decode(
    const unsigned char *bytesRef, long byteCount, long valueCount, unsigned short *valuesRef)
{
    if ( byteCount < HEADER_SIZE ) {
        return byteCount == 0 && valueCount == 0;
    }
    // Between them, the size of the table
    const long first = decodeNumber(bytesRef);
    const long last = decodeNumber(bytesRef + 4);
    const long codeBits = decodeNumber(bytesRef + 12);
    if ( first < 0 || last < first || last >= SYMBOL_COUNT || codeBits < 0 ) {
        return FALSE;
    }
    this->bytesRef = bytesRef + HEADER_SIZE;
    bitCount = (byteCount - HEADER_SIZE) * 8;
    place = 0;
    if ( !readLengths(first, last) || codeBits > bitCount - place ) {
        return FALSE;
    }
    bitCount = place + codeBits;
    makeCodes();
    long count = 0;
    while ( place < bitCount ) {
        const long symbol = readSymbol();
        if ( symbol == last ) {
            // Again the number before
            const long repeated = static_cast<long>(peekBits(RUN_BITS));
            place += RUN_BITS;
            if ( count == 0 || count + repeated > valueCount ) {
                return FALSE;
            }
            for ( long i = 0; i < repeated; i++ ) {
                valuesRef[count] = valuesRef[count - 1];
                count++;
            }
        } else if ( symbol < 0 || count >= valueCount ) {
            return FALSE;
        } else {
            valuesRef[count++] = static_cast<unsigned short>(symbol);
        }
    }
    return count == valueCount && place == bitCount;
}
