#ifndef BUMP_TEXTURES_GLSL
#define BUMP_TEXTURES_GLSL

#include "solidTexture/proceduralNoise.glsl"

// `BumpTextureFixture`: the normal n of a surface perturbed at a point of the
// space of the texture

rvec3 ripplesBump(rvec3 n, rvec3 p, real amount, real frequency, real phase, int waves)
{
    int sources = textureIntegers[TEXTURE_WAVES];
    int count = min(waves, textureIntegers[TEXTURE_WAVE_COUNT]);
    for ( int i = 0; i < count; i++ ) {
        rvec3 v = p - readTextureNumbers3(sources + 4 * i);
        real size = length(v);
        if ( size == real(0) ) size = real(1.0);
        n += v * (cycloidal(size * frequency + phase) * amount / size / real(waves));
    }
    return normalize(n);
}

rvec3 wavesBump(rvec3 n, rvec3 p, real amount, real frequency, real phase, int waves)
{
    int sources = textureIntegers[TEXTURE_WAVES];
    int count = min(waves, textureIntegers[TEXTURE_WAVE_COUNT]);
    for ( int i = 0; i < count; i++ ) {
        rvec4 source = readTextureNumbers4(sources + 4 * i);
        rvec3 v = p - source.xyz;
        real size = length(v);
        if ( size == real(0) ) size = real(1.0);
        n += v * (cycloidal(size * frequency * source.w + phase) * amount / source.w / size / real(waves));
    }
    return normalize(n);
}

rvec3 bumpsBump(rvec3 n, rvec3 p, real amount)
{
    return amount == real(0) ? n : normalize(n + amount * differentialNoise(p));
}

rvec3 dentsBump(rvec3 n, rvec3 p, real amount)
{
    if ( amount == real(0) ) return n;
    real value = noise(p);
    return normalize(n + value * value * value * amount * differentialNoise(p));
}

rvec3 wrinklesBump(rvec3 n, rvec3 p, real amount)
{
    if ( amount == real(0) ) return n;
    rvec3 sum = rvec3(0);
    real frequency = real(1.0);
    for ( int i = 0; i < 10; i++ ) {
        sum += abs(differentialNoise(p * frequency)) / frequency;
        frequency *= real(2.0);
    }
    return normalize(n + amount * sum);
}

#endif
