#ifndef PROCEDURAL_NOISE_GLSL
#define PROCEDURAL_NOISE_GLSL

#include "solidTexture/solidTextureTables.glsl"

// `ProceduralNoise` [PERL1985], with the tables of the CPU.
//
// The class moves the points by 10000 units, so that the cell of a point is
// its integer part. In single precision this would lose the digits of the
// position in the cell: here the cell is moved, after it is found.

const int NOISE_OFFSET = 10000;
const int NOISE_CELLS = 4096;

struct NoiseCell {
    ivec3 low;     // Integer coordinates, modulo NOISE_CELLS
    rvec3 inCell;  // Position from it
    rvec3 weight;  // Smooth weight of the next corner in each axis
};

NoiseCell findNoiseCell(rvec3 p)
{
    NoiseCell cell;
    rvec3 whole = floor(p);
    cell.inCell = p - whole;
    // The integer part truncates below the offset
    bvec3 isTruncated = lessThan(p, rvec3(-NOISE_OFFSET));
    for ( int i = 0; i < 3; i++ ) {
        if ( isTruncated[i] && cell.inCell[i] > real(0) ) {
            whole[i] += real(1.0);
            cell.inCell[i] -= real(1.0);
        }
    }
    rvec3 wrapped = whole - real(NOISE_CELLS) * floor(whole / real(NOISE_CELLS));
    cell.low = (ivec3(wrapped) + NOISE_OFFSET) & (NOISE_CELLS - 1);
    cell.weight = cell.inCell * cell.inCell * (real(3.0) - real(2.0) * cell.inCell);
    return cell;
}

int permuteNoise(int i)
{
    return textureIntegers[textureIntegers[TEXTURE_PERMUTATIONS] + i];
}

// Place of the gradients of the 8 corners of a cell; the corner c is at
// (c & 1, (c >> 1) & 1, c >> 2)
void hashNoiseCorners(ivec3 low, out int gradients[8])
{
    ivec3 high = (low + 1) & (NOISE_CELLS - 1);
    int table = textureIntegers[TEXTURE_GRADIENTS];
    for ( int x = 0; x < 2; x++ ) {
        int px = permuteNoise(x == 0 ? low.x : high.x);
        for ( int y = 0; y < 2; y++ ) {
            int py = permuteNoise(px ^ (y == 0 ? low.y : high.y));
            for ( int z = 0; z < 2; z++ ) {
                gradients[x + 2 * y + 4 * z] =
                    table + (permuteNoise(py ^ (z == 0 ? low.z : high.z)) & 0xFF);
            }
        }
    }
}

real noiseCornerWeight(NoiseCell cell, rvec3 corner)
{
    rvec3 w = mix(rvec3(1.0) - cell.weight, cell.weight, corner);
    return w.x * w.y * w.z;
}

// Between 0 and 1
real noise(rvec3 p)
{
    NoiseCell cell = findNoiseCell(p);
    int gradients[8];
    hashNoiseCorners(cell.low, gradients);
    real sum = real(0.5);
    for ( int c = 0; c < 8; c++ ) {
        rvec3 corner = rvec3(c & 1, (c >> 1) & 1, c >> 2);
        rvec4 g = readTextureNumbers4(gradients[c]);
        sum += noiseCornerWeight(cell, corner) * (real(0.5) * g.x + dot(g.yzw, cell.inCell - corner));
    }
    return clamp(sum, real(0), real(1));
}

rvec3 differentialNoise(rvec3 p)
{
    NoiseCell cell = findNoiseCell(p);
    int gradients[8];
    hashNoiseCorners(cell.low, gradients);
    rvec3 sum = rvec3(0);
    for ( int c = 0; c < 8; c++ ) {
        rvec3 corner = rvec3(c & 1, (c >> 1) & 1, c >> 2);
        rvec4 q = rvec4(real(0.5), cell.inCell - corner);
        rvec3 values = rvec3(dot(readTextureNumbers4(gradients[c]), q),
            dot(readTextureNumbers4(gradients[c] + 4), q), dot(readTextureNumbers4(gradients[c] + 8), q));
        sum += noiseCornerWeight(cell, corner) * values;
    }
    return sum;
}

real turbulence(rvec3 p, int octaves)
{
    real sum = real(0);
    real frequency = real(1.0);
    for ( int i = 0; i < octaves; i++ ) {
        sum += noise(p * frequency) / frequency;
        frequency *= real(2.0);
    }
    return sum;
}

rvec3 differentialTurbulence(rvec3 p, int octaves)
{
    rvec3 sum = rvec3(0);
    real frequency = real(1.0);
    for ( int i = 0; i < octaves; i++ ) {
        sum += differentialNoise(p * frequency) / frequency;
        frequency *= real(2.0);
    }
    return sum;
}

// `LookUpTableSine`
real tabulatedSine(real turns)
{
    int size = textureIntegers[TEXTURE_SINE_COUNT];
    return textureNumbers[textureIntegers[TEXTURE_SINES] + clamp(int(turns * real(size)), 0, size - 1)];
}

real cycloidal(real value)
{
    return value >= real(0) ? tabulatedSine(value - floor(value)) :
        -tabulatedSine(-value - floor(-value));
}

real triangleWave(real value)
{
    real offset = value >= real(0) ? value - floor(value) : value + real(1.0) + floor(-value);
    return offset >= real(0.5) ? real(2.0) * (real(1.0) - offset) : real(2.0) * offset;
}

#endif
