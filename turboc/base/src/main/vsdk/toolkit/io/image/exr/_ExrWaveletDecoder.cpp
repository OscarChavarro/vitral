#include "vsdk/toolkit/io/image/exr/_ExrWaveletDecoder.h"

_ExrWaveletDecoder::_ExrWaveletDecoder(unsigned short *valuesRef, int width, int height, BOOLEAN small):
    valuesRef(valuesRef),
    width(width),
    height(height),
    small(small)
{
}

void
_ExrWaveletDecoder::decodePair(unsigned short *firstRef, unsigned short *secondRef) const
{
    if ( small ) {
        const int average = static_cast<short>(*firstRef);
        const int difference = static_cast<short>(*secondRef);
        const int first = average + (difference & 1) + (difference >> 1);
        *firstRef = static_cast<unsigned short>(first);
        *secondRef = static_cast<unsigned short>(first - difference);
        return;
    }
    const int average = *firstRef;
    const int difference = *secondRef;
    const int second = (average - (difference >> 1)) & MASK;
    *firstRef = static_cast<unsigned short>((difference + second - HALF_RANGE) & MASK);
    *secondRef = static_cast<unsigned short>(second);
}

void
_ExrWaveletDecoder::decodeSquares(int side) const
{
    const int step = 2 * side;
    int y = 0;
    for ( ; y + step <= height; y += step ) {
        unsigned short *rowRef = valuesRef + static_cast<long>(y) * width;
        unsigned short *nextRowRef = rowRef + static_cast<long>(side) * width;
        int x = 0;
        for ( ; x + step <= width; x += step ) {
            decodePair(rowRef + x, nextRowRef + x);
            decodePair(rowRef + x + side, nextRowRef + x + side);
            decodePair(rowRef + x, rowRef + x + side);
            decodePair(nextRowRef + x, nextRowRef + x + side);
        }
        if ( (width & side) != 0 ) {
            decodePair(rowRef + x, nextRowRef + x);
        }
    }
    if ( (height & side) != 0 ) {
        unsigned short *rowRef = valuesRef + static_cast<long>(y) * width;
        for ( int x = 0; x + step <= width; x += step ) {
            decodePair(rowRef + x, rowRef + x + side);
        }
    }
}

void
_ExrWaveletDecoder::decode(unsigned short *valuesRef, int width, int height, int largest)
{
    const _ExrWaveletDecoder decoder(valuesRef, width, height, largest < SMALL_LIMIT);
    const int smallest = width < height ? width : height;
    int side = 1;
    while ( 2 * side <= smallest ) {
        side *= 2;
    }
    for ( side /= 2; side >= 1; side /= 2 ) {
        decoder.decodeSquares(side);
    }
}
