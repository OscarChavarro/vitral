#include "vsdk/toolkit/media/image/HalfFloatMipmaps.h"

#include <cmath>
#include <cstring>

#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"

const unsigned short HalfFloatMipmaps::ONE;

/**
The exponent and the mantissa go to their places in a number of 32 bits. The exponents of both kinds start at
different numbers, and a product corrects it.
*/
float
HalfFloatMipmaps::decode(unsigned short bits)
{
    const unsigned int wide = (bits & 0x7fffU) << 13 | (bits & 0x8000U) << 16;
    float value = 0.0f;
    std::memcpy(&value, &wide, sizeof(value));
    // 2 to the 112th
    return value * 5192296858534827628530496329220096.0f;
}

unsigned short
HalfFloatMipmaps::encode(float value)
{
    const unsigned int sign = std::signbit(value) ? 0x8000U : 0U;
    const float size = std::fabs(value);
    if ( !(size < 65520.0f) ) {
        return static_cast<unsigned short>(sign | (std::isnan(value) ? 0x7e00U : 0x7c00U));
    }
    if ( size < 1.0f / 16384.0f ) {
        // The smallest ones have no exponent
        return static_cast<unsigned short>(sign | static_cast<unsigned int>(std::lrint(size * 16777216.0f)));
    }
    unsigned int wide = 0;
    std::memcpy(&wide, &size, sizeof(wide));
    wide -= 112U << 23;
    const unsigned int rest = wide & 0x1fffU;
    unsigned int bits = wide >> 13;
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
    const long sideStep = width > 1 ? RGBAImageHDRUncompressed::COMPONENTS_PER_PIXEL : 0;
    const long rowSize = static_cast<long>(width) * RGBAImageHDRUncompressed::COMPONENTS_PER_PIXEL;
    const long rowStep = height > 1 ? rowSize : 0;
    unsigned short *targetRef = half->getRawImageDirectBuffer();
    for ( int y = 0; y < half->getYSize(); y++ ) {
        const unsigned short *sourceRef = image.getRawImageDirectBuffer() + 2 * y * rowSize;
        for ( int x = 0; x < half->getXSize(); x++ ) {
            for ( int i = 0; i < RGBAImageHDRUncompressed::COMPONENTS_PER_PIXEL; i++ ) {
                *targetRef++ = encode(0.25f *
                    (decode(sourceRef[0]) + decode(sourceRef[sideStep]) + decode(sourceRef[rowStep]) +
                        decode(sourceRef[rowStep + sideStep])));
                sourceRef++;
            }
            sourceRef += sideStep;
        }
    }
    return half;
}
