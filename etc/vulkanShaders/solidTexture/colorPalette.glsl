#ifndef COLOR_PALETTE_GLSL
#define COLOR_PALETTE_GLSL

#include "solidTexture/solidTextureTables.glsl"

// `RGBAColorPalette`, from textureIntegers[palette]: number of colors, 1 when
// they have positions, and their place in textureNumbers[], with 5 numbers for
// each one: position, r, g, b, a

const int PALETTE_ENTRY_SIZE = 5;

rvec4 readPaletteColor(int entries, int i)
{
    return readTextureNumbers4(entries + PALETTE_ENTRY_SIZE * i + 1);
}

rvec4 evaluatePalette(int palette, real value)
{
    int count = textureIntegers[palette];
    bool hasPositions = textureIntegers[palette + 1] != 0;
    int entries = textureIntegers[palette + 2];
    real t = clamp(value, real(0), real(1));
    if ( count == 0 ) return rvec4(0);
    if ( count == 1 ) return readPaletteColor(entries, 0);
    if ( hasPositions ) {
        for ( int i = 0; i < count - 1; i++ ) {
            real a = textureNumbers[entries + PALETTE_ENTRY_SIZE * i];
            real b = textureNumbers[entries + PALETTE_ENTRY_SIZE * (i + 1)];
            if ( a == b || t < a || t > b ) continue;
            return mix(readPaletteColor(entries, i), readPaletteColor(entries, i + 1), (t - a) / (b - a));
        }
        return rvec4(0);
    }
    int last = count - 1;
    int low = min(int(t * real(last)), last);
    return mix(readPaletteColor(entries, low), readPaletteColor(entries, min(low + 1, last)),
        t * real(last) - real(low));
}

#endif
