package vsdk.toolkit.io.image.exr;

import java.util.Arrays;

/**
Reads the numbers of 16 bits of a block of an OpenEXR picture with the compression PIZ: the ones that are more
frequent have codes with fewer bits (Huffman), and the last of the codes repeats the number before it.
*/
final class _ExrHuffmanDecoder
{
    private static final int HEADER_SIZE = 20;
    private static final int SYMBOL_COUNT = 65537;
    private static final int LARGEST_LENGTH = 58;
    private static final int LENGTH_BITS = 6;
    // From this length on, it says how many symbols have no code
    private static final int SHORT_RUN = 59;
    private static final int LONG_RUN = 63;
    private static final int RUN_BITS = 8;
    // The codes of up to these bits are found at once
    private static final int TABLE_BITS = 12;

    /// BORROW: bytes of the one that calls `decode`.
    private byte[] bytesRef;
    /// Of the first of the bits
    private int start;
    private long bitCount;
    // Bits read
    private long place;
    // Of each symbol: how many bits its code has, or 0
    private final byte[] lengths;
    // By length, and then in order: the symbols
    private final int[] symbols;
    private final long[] firstCodes;
    private final int[] counts;
    private final int[] starts;
    // Of each possible value of the next bits: symbol and length, together, or 0
    private final int[] table;

    _ExrHuffmanDecoder()
    {
        bytesRef = null;
        start = 0;
        bitCount = 0;
        place = 0;
        lengths = new byte[SYMBOL_COUNT];
        symbols = new int[SYMBOL_COUNT];
        firstCodes = new long[LARGEST_LENGTH + 1];
        counts = new int[LARGEST_LENGTH + 1];
        starts = new int[LARGEST_LENGTH + 1];
        table = new int[1 << TABLE_BITS];
    }

    /// @return -1 if it does not fit
    /// BORROW: `numberRef`: valid during the call.
    private static int decodeNumber(byte[] numberRef, int offset)
    {
        final int number = (numberRef[offset] & 0xFF) | (numberRef[offset + 1] & 0xFF) << 8 |
            (numberRef[offset + 2] & 0xFF) << 16 | (numberRef[offset + 3] & 0xFF) << 24;
        return number < 0 ? -1 : number;
    }

    /// After the last bit there are zeros
    /// PRE: `count` is from 1 to 24
    private int peekBits(int count)
    {
        final long byteCount = (bitCount + 7) / 8;
        final long first = place / 8;
        int bits = 0;
        for ( long i = first; i < first + 4; i++ ) {
            bits = bits << 8 | (i < byteCount ? bytesRef[start + (int)i] & 0xFF : 0);
        }
        return bits << (int)(place % 8) >>> (32 - count);
    }

    private boolean readLengths(int first, int last)
    {
        Arrays.fill(lengths, (byte)0);
        int symbol = first;
        while ( symbol <= last ) {
            final int length = peekBits(LENGTH_BITS);
            place += LENGTH_BITS;
            if ( length >= SHORT_RUN ) {
                symbol += length - SHORT_RUN + 2;
                if ( length == LONG_RUN ) {
                    symbol += peekBits(RUN_BITS);
                    place += RUN_BITS;
                }
            }
            else {
                lengths[symbol] = (byte)length;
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
    private void makeCodes()
    {
        Arrays.fill(counts, 0);
        for ( int i = 0; i < SYMBOL_COUNT; i++ ) {
            counts[lengths[i]]++;
        }
        counts[0] = 0;
        long code = 0;
        for ( int i = LARGEST_LENGTH; i > 0; i-- ) {
            firstCodes[i] = code;
            code = (code + counts[i]) >> 1;
        }
        int startOfLength = 0;
        final int[] next = new int[LARGEST_LENGTH + 1];
        for ( int i = 0; i <= LARGEST_LENGTH; i++ ) {
            starts[i] = startOfLength;
            next[i] = startOfLength;
            startOfLength += counts[i];
        }
        Arrays.fill(table, 0);
        for ( int i = 0; i < SYMBOL_COUNT; i++ ) {
            final int length = lengths[i];
            if ( length == 0 ) {
                continue;
            }
            final long symbolCode = firstCodes[length] + (next[length] - starts[length]);
            symbols[next[length]++] = i;
            if ( length <= TABLE_BITS && symbolCode < 1L << length ) {
                final int first = (int)symbolCode << (TABLE_BITS - length);
                for ( int j = 0; j < 1 << (TABLE_BITS - length); j++ ) {
                    table[first + j] = i << LENGTH_BITS | length;
                }
            }
        }
    }

    /// @return the next symbol, or -1 if there is no code like it
    private int readSymbol()
    {
        final int found = table[peekBits(TABLE_BITS)];
        if ( found != 0 ) {
            place += found & ((1 << LENGTH_BITS) - 1);
            return found >> LENGTH_BITS;
        }
        long code = 0;
        for ( int length = 1; length <= LARGEST_LENGTH; length++ ) {
            code = code << 1 | peekBits(1);
            place++;
            if ( code >= firstCodes[length] && code - firstCodes[length] < counts[length] ) {
                return symbols[starts[length] + (int)(code - firstCodes[length])];
            }
        }
        return -1;
    }

    /**
    @param firstByte place of the first byte
    @param byteCount how many of `bytesRef` there are from it
    @param valueCount how many numbers there have to be
    @param valuesRef takes them
    @return false if they are damaged
    */
    /// BORROW: `bytesRef`, `valuesRef`: valid during the call.
    boolean decode(byte[] bytesRef, int firstByte, int byteCount, int valueCount, char[] valuesRef)
    {
        if ( byteCount < HEADER_SIZE ) {
            return byteCount == 0 && valueCount == 0;
        }
        // Between them, the size of the table
        final int first = decodeNumber(bytesRef, firstByte);
        final int last = decodeNumber(bytesRef, firstByte + 4);
        final int codeBits = decodeNumber(bytesRef, firstByte + 12);
        if ( first < 0 || last < first || last >= SYMBOL_COUNT || codeBits < 0 ) {
            return false;
        }
        this.bytesRef = bytesRef;
        start = firstByte + HEADER_SIZE;
        bitCount = (byteCount - HEADER_SIZE) * 8L;
        place = 0;
        if ( !readLengths(first, last) || codeBits > bitCount - place ) {
            return false;
        }
        bitCount = place + codeBits;
        makeCodes();
        int count = 0;
        while ( place < bitCount ) {
            final int symbol = readSymbol();
            if ( symbol == last ) {
                // Again the number before
                final int repeated = peekBits(RUN_BITS);
                place += RUN_BITS;
                if ( count == 0 || count + repeated > valueCount ) {
                    return false;
                }
                for ( int i = 0; i < repeated; i++ ) {
                    valuesRef[count] = valuesRef[count - 1];
                    count++;
                }
            }
            else if ( symbol < 0 || count >= valueCount ) {
                return false;
            }
            else {
                valuesRef[count++] = (char)symbol;
            }
        }
        return count == valueCount && place == bitCount;
    }
}
