#include "vsdk/toolkit/io/image/exr/_ExrHuffmanDecoder.h"

#include "java/util/ArrayList.txx"

const int _ExrHuffmanDecoder::LARGEST_LENGTH;

_ExrHuffmanDecoder::_ExrHuffmanDecoder():
    bytesRef(nullptr),
    bitCount(0),
    place(0),
    lengths(SYMBOL_COUNT),
    symbols(SYMBOL_COUNT),
    firstCodes(),
    counts(),
    starts(),
    table(1 << TABLE_BITS)
{
    for ( int i = 0; i < SYMBOL_COUNT; i++ ) {
        lengths.add(0);
        symbols.add(0);
    }
    for ( int i = 0; i < 1 << TABLE_BITS; i++ ) {
        table.add(0);
    }
}

long
_ExrHuffmanDecoder::decodeNumber(const unsigned char *numberRef)
{
    const unsigned int number = static_cast<unsigned int>(numberRef[0]) |
        static_cast<unsigned int>(numberRef[1]) << 8 | static_cast<unsigned int>(numberRef[2]) << 16 |
        static_cast<unsigned int>(numberRef[3]) << 24;
    return number > 0x7fffffffU ? -1 : static_cast<long>(number);
}

/// PRE: `count` is from 1 to 24
unsigned int
_ExrHuffmanDecoder::peekBits(int count) const
{
    const long byteCount = (bitCount + 7) / 8;
    const long first = place / 8;
    unsigned int bits = 0;
    for ( long i = first; i < first + 4; i++ ) {
        bits = bits << 8 | (i < byteCount ? bytesRef[i] : 0U);
    }
    return bits << (place % 8) >> (32 - count);
}

bool
_ExrHuffmanDecoder::readLengths(int first, int last)
{
    for ( int i = 0; i < SYMBOL_COUNT; i++ ) {
        lengths.set(i, 0);
    }
    int symbol = first;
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
            return false;
        }
    }
    // The codes start in a byte of their own
    place = (place + 7) / 8 * 8;
    return true;
}

/// The code of each symbol is the one before it among those of its length, plus 1; the longest ones start at 0
void
_ExrHuffmanDecoder::makeCodes()
{
    for ( int &count : counts ) {
        count = 0;
    }
    for ( int i = 0; i < SYMBOL_COUNT; i++ ) {
        counts[lengths.get(i)]++;
    }
    counts[0] = 0;
    unsigned long long code = 0;
    for ( int i = LARGEST_LENGTH; i > 0; i-- ) {
        firstCodes[i] = code;
        code = (code + static_cast<unsigned long long>(counts[i])) >> 1;
    }
    int start = 0;
    int next[LARGEST_LENGTH + 1];
    for ( int i = 0; i <= LARGEST_LENGTH; i++ ) {
        starts[i] = start;
        next[i] = start;
        start += counts[i];
    }
    for ( int i = 0; i < 1 << TABLE_BITS; i++ ) {
        table.set(i, 0);
    }
    for ( int i = 0; i < SYMBOL_COUNT; i++ ) {
        const int length = lengths.get(i);
        if ( length == 0 ) {
            continue;
        }
        const unsigned long long symbolCode =
            firstCodes[length] + static_cast<unsigned long long>(next[length] - starts[length]);
        symbols.set(next[length]++, i);
        if ( length <= TABLE_BITS && symbolCode < 1ULL << length ) {
            const int first = static_cast<int>(symbolCode) << (TABLE_BITS - length);
            for ( int j = 0; j < 1 << (TABLE_BITS - length); j++ ) {
                table.set(first + j, i << LENGTH_BITS | length);
            }
        }
    }
}

int
_ExrHuffmanDecoder::readSymbol()
{
    const int found = table.get(static_cast<long>(peekBits(TABLE_BITS)));
    if ( found != 0 ) {
        place += found & ((1 << LENGTH_BITS) - 1);
        return found >> LENGTH_BITS;
    }
    unsigned long long code = 0;
    for ( int length = 1; length <= LARGEST_LENGTH; length++ ) {
        code = code << 1 | peekBits(1);
        place++;
        if ( code >= firstCodes[length] &&
            code - firstCodes[length] < static_cast<unsigned long long>(counts[length]) ) {
            return symbols.get(starts[length] + static_cast<long>(code - firstCodes[length]));
        }
    }
    return -1;
}

bool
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
        return false;
    }
    this->bytesRef = bytesRef + HEADER_SIZE;
    bitCount = (byteCount - HEADER_SIZE) * 8;
    place = 0;
    if ( !readLengths(static_cast<int>(first), static_cast<int>(last)) || codeBits > bitCount - place ) {
        return false;
    }
    bitCount = place + codeBits;
    makeCodes();
    long count = 0;
    while ( place < bitCount ) {
        const int symbol = readSymbol();
        if ( symbol == last ) {
            // Again the number before
            const long repeated = static_cast<long>(peekBits(RUN_BITS));
            place += RUN_BITS;
            if ( count == 0 || count + repeated > valueCount ) {
                return false;
            }
            for ( long i = 0; i < repeated; i++ ) {
                valuesRef[count] = valuesRef[count - 1];
                count++;
            }
        } else if ( symbol < 0 || count >= valueCount ) {
            return false;
        } else {
            valuesRef[count++] = static_cast<unsigned short>(symbol);
        }
    }
    return count == valueCount && place == bitCount;
}
