#ifndef __EXR_WAVELET_DECODER__
#define __EXR_WAVELET_DECODER__

/**
Makes the numbers of a block of an OpenEXR picture with the compression PIZ from its averages and differences (Haar),
from the largest squares to the smallest ones.
*/
class _ExrWaveletDecoder {
  private:
    /// With less than this, the sums do not go out of 16 bits
    static const int SMALL_LIMIT = 1 << 14;
    static const int HALF_RANGE = 0x8000;
    static const int MASK = 0xffff;

    /// BORROW: values of the block; valid while this object lives; never deleted here.
    unsigned short *valuesRef;
    const int width;
    const int height;
    const bool small;

    _ExrWaveletDecoder(const _ExrWaveletDecoder &other);
    _ExrWaveletDecoder &operator=(const _ExrWaveletDecoder &other);

    /// BORROW: `valuesRef`: kept; never deleted here.
    _ExrWaveletDecoder(unsigned short *valuesRef, int width, int height, bool small);
    /// From an average and a difference to the two numbers
    /// BORROW: `firstRef`, `secondRef`: valid during the call; never deleted here.
    void decodePair(unsigned short *firstRef, unsigned short *secondRef) const;
    void decodeSquares(int side) const;

  public:
    /**
    @param valuesRef rows of `width` numbers, which change
    @param largest of all of them
    */
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    static void decode(unsigned short *valuesRef, int width, int height, int largest);
};

#endif
