#ifndef __DITHERING__
#define __DITHERING__
#include <stdint.h>

class Dithering {
public:
    static constexpr unsigned MAX_COLORS = 256;

    class Palette {
    private:
        unsigned count;
        int rgb[MAX_COLORS * 3];

    public:
        unsigned int getCount() const { return count; }
        void setCount(unsigned int value) { count = value; }
        /// BORROW (return): array `rgb`; never deleted by the caller.
        const int *getRgb() const { return rgb; }
        /// BORROW (return): array `rgb`; never deleted by the caller.
        int *getRgb() { return rgb; }
    };

    enum class Method { Nearest, Ordered, FloydSteinberg };

    /**
    @return the threshold of the 8x8 ordered (Bayer) dithering matrix at a
    pixel, in [0, 63]; the one of orderedRgb565 and of the Ordered method
    */
    static int orderedThreshold(unsigned x, unsigned y);

    /// BORROW: `rgbRef`: valid during the call; never deleted here.
    static void orderedRgb565(uint8_t *rgbRef, unsigned width, unsigned height);

    /// BORROW: `rgbRef`, `outRef`: valid during the call; never deleted here.
    static bool optimizePalette(const uint8_t *rgbRef, unsigned width, unsigned height, unsigned colors, Palette *outRef);

    /// BORROW: `rgbRef`, `indicesRef`: valid during the call; never deleted here.
    static bool convert(Method method, const uint8_t *rgbRef, unsigned width, unsigned height, const Palette &palette,
                        uint8_t *indicesRef);

private:
    class Finder;
    static constexpr unsigned BAYER_SIZE = 8;

    /// BORROW: `rgbRef`, `indicesRef`: valid during the call; never deleted here.
    static void convertNearest(Finder &finder, const uint8_t *rgbRef, unsigned width, unsigned height, uint8_t *indicesRef);
    /// BORROW: `rgbRef`, `indicesRef`: valid during the call; never deleted here.
    static void convertOrdered(Finder &finder, const uint8_t *rgbRef, unsigned width, unsigned height,
                               unsigned spread, uint8_t *indicesRef);
    /// BORROW: `rgbRef`, `indicesRef`: valid during the call; never deleted here.
    static bool convertFloydSteinberg(Finder &finder, const uint8_t *rgbRef, unsigned width, unsigned height,
                                      uint8_t *indicesRef);
    static int bayer(unsigned x, unsigned y);
    static unsigned spreadOf(unsigned colors);
    static int clamp(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }
};

#endif
