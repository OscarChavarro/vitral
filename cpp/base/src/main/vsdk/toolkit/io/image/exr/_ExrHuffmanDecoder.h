#ifndef __EXR_HUFFMAN_DECODER__
#define __EXR_HUFFMAN_DECODER__

#include "java/util/ArrayList.h"

/**
Reads the numbers of 16 bits of a block of an OpenEXR picture with the compression PIZ: the ones that are more
frequent have codes with fewer bits (Huffman), and the last of the codes repeats the number before it.
*/
class _ExrHuffmanDecoder {
  private:
    static const int HEADER_SIZE = 20;
    static const int SYMBOL_COUNT = 65537;
    static const int LARGEST_LENGTH = 58;
    static const int LENGTH_BITS = 6;
    // From this length on, it says how many symbols have no code
    static const int SHORT_RUN = 59;
    static const int LONG_RUN = 63;
    static const int RUN_BITS = 8;
    // The codes of up to these bits are found at once
    static const int TABLE_BITS = 12;

    /// BORROW: bytes of the one that calls `decode`; never deleted here.
    const unsigned char *bytesRef;
    long bitCount;
    // Bits read
    long place;
    // Of each symbol: how many bits its code has, or 0
    java::ArrayList<unsigned char> lengths;
    // By length, and then in order: the symbols
    java::ArrayList<int> symbols;
    unsigned long long firstCodes[LARGEST_LENGTH + 1];
    int counts[LARGEST_LENGTH + 1];
    int starts[LARGEST_LENGTH + 1];
    // Of each possible value of the next bits: symbol and length, together, or 0
    java::ArrayList<int> table;

    _ExrHuffmanDecoder(const _ExrHuffmanDecoder &other);
    _ExrHuffmanDecoder &operator=(const _ExrHuffmanDecoder &other);

    static long decodeNumber(const unsigned char *numberRef);
    /// After the last bit there are zeros
    unsigned int peekBits(int count) const;
    bool readLengths(int first, int last);
    void makeCodes();
    /// @return the next symbol, or -1 if there is no code like it
    int readSymbol();

  public:
    _ExrHuffmanDecoder();

    /**
    @param byteCount how many of `bytesRef` there are
    @param valueCount how many numbers there have to be
    @param valuesRef takes them
    @return false if they are damaged
    */
    /// BORROW: `bytesRef`, `valuesRef`: valid during the call; never deleted here.
    bool decode(const unsigned char *bytesRef, long byteCount, long valueCount, unsigned short *valuesRef);
};

#endif
