/**
Implements texture-space transforms (translate/rotate/scale/copy) for POV-Ray
material descriptors, plus the global default texture and color-map sampling.
The Perlin noise primitives (Noise, DNoise, Turbulence, DTurbulence, cycloidal,
triangleWave) are implemented in ProceduralNoise. Color, bump, and map texture
routines are in ColorTextureFixture.cpp, BumpTextureFixture.cpp, and
MapTextureFixture.cpp respectively.
*/

#include <cstdlib>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/statistics/SolidTextureStatistics.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/palette/RGBAColorPalette.h"
#include "vsdk/toolkit/media/solidTexture/TextureUtils.h"

namespace {
constexpr long kWaveRandomMask = 0x7FFF;
constexpr float kWaveRandomDivisor = static_cast<float>(kWaveRandomMask);
}

TextureUtils::TextureUtils(SolidTextureStatistics *statsRef)
    : proceduralNoise(new ProceduralNoise(statsRef))
{
}

void
TextureUtils::initialize(SolidTextureStatistics *statsRef)
{
    // The same object is kept: the texture fixtures refer to it
    if (proceduralNoise == nullptr) {
        proceduralNoise = new ProceduralNoise(statsRef);
    } else {
        proceduralNoise->reset(statsRef);
    }
}

ProceduralNoise&
TextureUtils::getProceduralNoise()
{
    if (!proceduralNoise) {
        proceduralNoise = new ProceduralNoise();
    }
    return *proceduralNoise;
}

double
TextureUtils::floorInline(double x)
{
    return java::Math::floor(x);
}

double
TextureUtils::fabsInline(double x)
{
    return (x < 0.0) ? (0.0 - x) : x;
}

void
TextureUtils::computeColor(
    ColorRgba *colorRef, const RGBAColorPalette *colorMapRef, double value)
{
    /// OWN: deleted in this function.
    const ColorRgba *c = colorMapRef->evalLinear(value);
    *colorRef = *c;
    delete c;
}

void
TextureUtils::initializeNoise(int numberOfWaves)
{
    Vector3Dd point;

    getProceduralNoise().initialize();

    frequencyInstance.clear();
    waveSourcesInstance.clear();
    frequencyInstance.ensureCapacity(numberOfWaves);
    waveSourcesInstance.ensureCapacity(numberOfWaves);

    for (int i = 0; i < numberOfWaves; i++) {
        frequencyInstance.add(0.0);
        waveSourcesInstance.add(Vector3Dd());
    }

    for (int i = 0; i < numberOfWaves; i++) {
        proceduralNoise->differentialNoise(&point, (double)i, 0.0, 0.0);
        this->waveSources()[i] = point.normalizedFast();
        this->waveFrequency()[i] = (rand() & kWaveRandomMask) / kWaveRandomDivisor + 0.01;
    }
}
