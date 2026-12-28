#ifndef __EXR_HUFFMAN_DECODER__
#define __EXR_HUFFMAN_DECODER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"

/**
Reads the numbers of 16 bits of a block of an OpenEXR picture with the compression PIZ: the ones that are more
frequent have codes with fewer bits (Huffman), and the last of the codes repeats the number before it.
*/
class _ExrHuffmanDecoder {
  private:
    enum { HEADER_SIZE = 20 };
    static const long SYMBOL_COUNT;
    enum { LARGEST_LENGTH = 58 };
    enum { LENGTH_BITS = 6 };
    // From this length on, it says how many symbols have no code
    enum { SHORT_RUN = 59 };
    enum { LONG_RUN = 63 };
    enum { RUN_BITS = 8 };
    // The codes of up to these bits are found at once
    enum { TABLE_BITS = 12 };

    /// BORROW: bytes of the one that calls `decode`; never deleted here.
    const unsigned char *bytesRef;
    long bitCount;
    // Bits read
    long place;
    // Of each symbol: how many bits its code has, or 0
    ArrayList<unsigned char> lengths;
    // By length, and then in order: the symbols
    ArrayList<long> symbols;
    unsigned long firstCodes[LARGEST_LENGTH + 1];
    long counts[LARGEST_LENGTH + 1];
    long starts[LARGEST_LENGTH + 1];
    // Of each possible value of the next bits: symbol and length, together, or 0
    ArrayList<long> table;

    _ExrHuffmanDecoder(const _ExrHuffmanDecoder &other);
    _ExrHuffmanDecoder &operator=(const _ExrHuffmanDecoder &other);

    static long decodeNumber(const unsigned char *numberRef);
    /// After the last bit there are zeros
    unsigned long peekBits(int count) const;
    BOOLEAN readLengths(long first, long last);
    void makeCodes();
    /// @return the next symbol, or -1 if there is no code like it
    long readSymbol();

  public:
    _ExrHuffmanDecoder();

    /**
    @param byteCount how many of `bytesRef` there are
    @param valueCount how many numbers there have to be
    @param valuesRef takes them
    @return FALSE if they are damaged
    */
    /// BORROW: `bytesRef`, `valuesRef`: valid during the call; never deleted here.
    BOOLEAN decode(const unsigned char *bytesRef, long byteCount, long valueCount, unsigned short *valuesRef);
};

#endif
