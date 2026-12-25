#ifndef SOLID_TEXTURE_TABLES_GLSL
#define SOLID_TEXTURE_TABLES_GLSL

#include "common/real.glsl"

// The data of the solid textures: three tables of plain numbers, written by
// `VulkanSolidTextureTables`. An integrator that adds its own data to them
// (materials, lights) keeps their places.
//
// textureIntegers[0..5]: place of the permutation table of `ProceduralNoise`
//     in textureIntegers[]; places of its gradients and of its table of sines
//     in textureNumbers[]; size of the table of sines; place of the sources of
//     waves of `TextureUtils` (4 numbers each: position, frequency), and their
//     number

#ifndef SOLID_TEXTURE_SET
#define SOLID_TEXTURE_SET 0
#endif
#ifndef SOLID_TEXTURE_BINDING
#define SOLID_TEXTURE_BINDING 5
#endif

layout(std430, set = SOLID_TEXTURE_SET, binding = SOLID_TEXTURE_BINDING)
readonly buffer TextureNumberTable {
    real textureNumbers[];
};
layout(std430, set = SOLID_TEXTURE_SET, binding = SOLID_TEXTURE_BINDING + 1)
readonly buffer TextureIntegerTable {
    int textureIntegers[];
};
layout(std430, set = SOLID_TEXTURE_SET, binding = SOLID_TEXTURE_BINDING + 2)
readonly buffer TextureTexelTable {
    uint textureTexels[];
};

const int TEXTURE_PERMUTATIONS = 0;
const int TEXTURE_GRADIENTS = 1;
const int TEXTURE_SINES = 2;
const int TEXTURE_SINE_COUNT = 3;
const int TEXTURE_WAVES = 4;
const int TEXTURE_WAVE_COUNT = 5;

rvec3 readTextureNumbers3(int i)
{
    return rvec3(textureNumbers[i], textureNumbers[i + 1], textureNumbers[i + 2]);
}

rvec4 readTextureNumbers4(int i)
{
    return rvec4(textureNumbers[i], textureNumbers[i + 1], textureNumbers[i + 2], textureNumbers[i + 3]);
}

// Remainder with the sign of x, as fmod of C: `mod` has the one of y
real truncatedRemainder(real x, real y)
{
    return x - y * trunc(x / y);
}

#endif
