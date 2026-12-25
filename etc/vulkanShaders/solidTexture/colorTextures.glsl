#ifndef COLOR_TEXTURES_GLSL
#define COLOR_TEXTURES_GLSL

#include "solidTexture/colorPalette.glsl"
#include "solidTexture/proceduralNoise.glsl"

// `ColorTextureFixture`: color of a solid texture at a point of its space.
// palette: place of the palette (`colorPalette.glsl`), or -1 for the colors of
//     the texture itself

rvec3 displaceByTurbulence(rvec3 p, real amount, int octaves)
{
    return amount == real(0) ? p : p + amount * differentialTurbulence(p, octaves);
}

rvec4 grayOrPalette(real value, int palette)
{
    return palette >= 0 ? evaluatePalette(palette, value) : rvec4(value, value, value, real(0));
}

rvec4 agateTexture(rvec3 p, int octaves, int palette)
{
    real value = rpow(real(0.5) * (cycloidal(real(1.3LF) * turbulence(p, octaves) + real(1.1LF) * p.z) + real(1.0)),
        real(0.77LF));
    if ( palette >= 0 ) return evaluatePalette(palette, value);
    real hue = real(1.0) - value;
    if ( value < real(0.5) ) {
        return rvec4(real(1.0) - value / real(10.0), real(1.0) - value / real(5.0), hue, real(0));
    }
    if ( value < real(0.6LF) ) return rvec4(real(0.9LF), real(0.7LF), hue, real(0));
    return rvec4(real(0.6LF) + hue, real(0.3LF) + hue, hue, real(0));
}

rvec4 bozoTexture(rvec3 p, real amount, int octaves, int palette)
{
    real value = noise(displaceByTurbulence(p, amount, octaves));
    if ( palette >= 0 ) return evaluatePalette(palette, value);
    if ( value < real(0.4LF) ) return rvec4(1, 1, 1, 0);
    if ( value < real(0.6LF) ) return rvec4(0, 1, 0, 0);
    if ( value < real(0.8LF) ) return rvec4(0, 0, 1, 0);
    return rvec4(1, 0, 0, 0);
}

rvec4 brickTexture(rvec3 p, rvec4 mortarColor, rvec4 brickColor, real mortar)
{
    rvec3 inBrick = abs(p - trunc(p));
    for ( int i = 0; i < 3; i++ ) {
        if ( inBrick[i] > real(0) && inBrick[i] < mortar ) return mortarColor;
    }
    return brickColor;
}

// Whether the point is in a cell of the first color
bool isOddCheckerCell(rvec3 p, real tolerance)
{
    rvec3 cell = floor(p + tolerance);
    real sum = cell.x + cell.y + cell.z;
    return sum - real(2.0) * floor(real(0.5) * sum) != real(0);
}

rvec4 gradientTexture(rvec3 p, real amount, int octaves, int palette, rvec3 axes)
{
    if ( palette < 0 ) return rvec4(0);
    rvec3 q = abs(displaceByTurbulence(p, amount, octaves));
    rvec3 fraction = q - floor(q);
    real value = real(0);
    for ( int i = 0; i < 3; i++ ) {
        if ( axes[i] != real(0) ) value += fraction[i];
    }
    return evaluatePalette(palette, value > real(1.0) ? value - floor(value) : value);
}

rvec4 graniteTexture(rvec3 p, int palette)
{
    real value = real(0);
    real frequency = real(1.0);
    for ( int i = 0; i < 6; i++ ) {
        value += abs(real(0.5) - noise(real(4.0) * frequency * p)) / frequency;
        frequency *= real(2.0);
    }
    return grayOrPalette(value, palette);
}

rvec4 marbleTexture(rvec3 p, real amount, int octaves, int palette)
{
    real value = triangleWave(p.x + turbulence(p, octaves) * amount);
    if ( palette >= 0 ) return evaluatePalette(palette, value);
    if ( value < real(0) ) return rvec4(real(0.9LF), real(0.8LF), real(0.8LF), real(0));
    if ( value >= real(0.9LF) ) return rvec4(0);
    real hue = real(0.8LF) - real(0.8LF) * value;
    return rvec4(real(0.9LF), hue, hue, real(0));
}

rvec4 spottedTexture(rvec3 p, int palette)
{
    return grayOrPalette(noise(p), palette);
}

rvec4 woodTexture(rvec3 p, real amount, int octaves, int palette)
{
    rvec3 displacement = differentialTurbulence(p, octaves);
    rvec2 ring = rvec2(cycloidal((p.x + displacement.x) * amount) + p.x,
        cycloidal((p.y + displacement.y) * amount) + p.y);
    real value = triangleWave(length(ring));
    if ( palette >= 0 ) return evaluatePalette(palette, value);
    return value > real(0.6LF) ? rvec4(real(0.4LF), real(0.133LF), real(0.066LF), real(0)) :
        rvec4(real(0.666LF), real(0.312LF), real(0.2LF), real(0));
}

rvec4 leopardTexture(rvec3 p, real amount, int octaves, int palette)
{
    rvec3 q = displaceByTurbulence(p, amount, octaves);
    real mean = (rsin(q.x) + rsin(q.y) + rsin(q.z)) / real(3.0);
    return grayOrPalette(mean * mean, palette);
}

rvec4 onionTexture(rvec3 p, real amount, int octaves, int palette)
{
    real radius = length(displaceByTurbulence(p, amount, octaves));
    return grayOrPalette(radius - floor(radius), palette);
}

#endif
