#include "vsdk/toolkit/media/image/HalfFloatMipmaps.h"

#include <limits.h>
#include <math.h>
#include <string.h>

#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"

/// A whole number of 32 bits, as the `float`: `long` has 64 in some machines, and `int` has 16 in DOS
#if UINT_MAX > 0xffff
typedef unsigned int FloatBits;
#else
typedef unsigned long FloatBits;
#endif

const unsigned short HalfFloatMipmaps::ONE = 0x3c00;

/**
The exponent and the mantissa go to their places in a number of 32 bits. The exponents of both kinds start at
different numbers, and a product corrects it.
*/
float
HalfFloatMipmaps::decode(unsigned short bits)
{
    const FloatBits wide = (FloatBits)(bits & 0x7fffU) << 13 | (FloatBits)(bits & 0x8000U) << 16;
    float value = 0.0f;
    memcpy(&value, &wide, sizeof(value));
    // 2 to the 112th
    return value * 5192296858534827628530496329220096.0f;
}

unsigned short
HalfFloatMipmaps::encode(float value)
{
    FloatBits raw = 0;
    memcpy(&raw, &value, sizeof(value));
    const FloatBits sign = (raw >> 16) & 0x8000U;
    const float size = fabs(value);
    if ( !(size < 65520.0f) ) {
        return static_cast<unsigned short>(sign | (value != value ? 0x7e00U : 0x7c00U));
    }
    if ( size < 1.0f / 16384.0f ) {
        // The smallest ones have no exponent
        const float scaled = size * 16777216.0f;
        unsigned long rounded = (unsigned long)scaled;
        const float fraction = scaled - rounded;
        if ( fraction > 0.5f || (fraction == 0.5f && (rounded & 1)) ) rounded++;
        return (unsigned short)(sign | rounded);
    }
    FloatBits wide = 0;
    memcpy(&wide, &size, sizeof(size));
    wide -= (FloatBits)112 << 23;
    const FloatBits rest = wide & 0x1fffU;
    FloatBits bits = wide >> 13;
    // To the closest one, and from the middle to the even one
    if ( rest > 0x1000U || (rest == 0x1000U && (bits & 1U) != 0U) ) {
        bits++;
    }
    return static_cast<unsigned short>(sign | bits);
}

RGBAImageHDRUncompressed *
HalfFloatMipmaps::createHalf(const RGBAImageHDRUncompressed &image)
{
    const int width = image.getXSize();
    const int height = image.getYSize();
    /// OWN: returned to the caller.
    RGBAImageHDRUncompressed *half = new RGBAImageHDRUncompressed();
    half->allocate(width > 1 ? width / 2 : 1, height > 1 ? height / 2 : 1);
    for ( int y = 0; y < half->getYSize(); y++ ) {
        for ( int x = 0; x < half->getXSize(); x++ ) {
            RGBAPixelHDR samples[4];
            for ( int i = 0; i < 4; i++ ) {
                image.getPixel(2*x + (width > 1 ? i%2 : 0), 2*y + (height > 1 ? i/2 : 0), &samples[i]);
            }
            RGBAPixelHDR pixel;
            pixel.setR(encode(0.25f * (decode(samples[0].getR()) +
                decode(samples[1].getR()) +
                decode(samples[2].getR()) +
                decode(samples[3].getR()))));
            pixel.setG(encode(0.25f * (decode(samples[0].getG()) +
                decode(samples[1].getG()) +
                decode(samples[2].getG()) +
                decode(samples[3].getG()))));
            pixel.setB(encode(0.25f * (decode(samples[0].getB()) +
                decode(samples[1].getB()) +
                decode(samples[2].getB()) +
                decode(samples[3].getB()))));
            pixel.setA(encode(0.25f * (decode(samples[0].getA()) +
                decode(samples[1].getA()) +
                decode(samples[2].getA()) +
                decode(samples[3].getA()))));
            half->setPixel(x, y, pixel);
        }
    }
    return half;
}
