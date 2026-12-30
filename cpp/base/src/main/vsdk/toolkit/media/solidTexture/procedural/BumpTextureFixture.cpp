/**
Implements solid texturing functions that perturb the surface normal to create bumpy effects.

References:
[PERL1985] "An Image Synthesizer" (SIGGRAPH '85, Vol. 19 No. 3, pp. 287-296).
"The RenderMan Companion" (Addison Wesley).
*/

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/solidTexture/procedural/BumpTextureFixture.h"
#include "vsdk/toolkit/media/solidTexture/procedural/ProceduralNoise.h"
#include "vsdk/toolkit/media/solidTexture/TextureUtils.h"

BumpTextureFixture::BumpTextureFixture(
    const ProceduralNoise *inProceduralNoiseRef,
    TextureUtils *inTextureUtilsRef)
    : proceduralNoiseRef(inProceduralNoiseRef), textureUtilsRef(inTextureUtilsRef)
{
}

/**
[PERL1985].291-292 - Ripples: superimposed wave fronts from point sources.
Implements: normal += wave(point - center), wave(v) = direction(v) * cycloid(norm(v)).
*/
void
BumpTextureFixture::ripples(
    double x, double y, double z, double bumpAmount, double frequency,
    double phase, int numberOfWaves, Vector3Dd *normalRef) const
{
    int i;
    Vector3Dd point;
    double length;
    double scalar;
    double index;

    for (i = 0; i < numberOfWaves; i++) {
        point = Vector3Dd(x, y, z);
        point = point.subtract(textureUtilsRef->waveSources()[i]);
        length = point.dotProduct(point);
        if (length == 0.0) {
            length = 1.0;
        }

        length = java::Math::sqrt(length);
        index = length * frequency + phase;
        scalar = proceduralNoiseRef->cycloidal(index) * bumpAmount;

        point = point.multiply(scalar / length / (double)numberOfWaves);
        *normalRef = normalRef->add(point);
    }
    *normalRef = (*normalRef).normalizedFast();
}

/**
[PERL1985].291-292 - Waves: superimposed wave fronts with 1/f frequency distribution.
Implements: wave(v) = direction((point-c)*f)/f with per-source frequency scaling.
*/
void
BumpTextureFixture::waves(
    double x, double y, double z, double bumpAmount, double frequency,
    double phase, int numberOfWaves, Vector3Dd *normalRef) const
{
    int i;
    Vector3Dd point;
    double length;
    double scalar;
    double index;
    double sinValue;

    for (i = 0; i < numberOfWaves; i++) {
        point = Vector3Dd(x, y, z);
        point = point.subtract(textureUtilsRef->waveSources()[i]);
        length = point.dotProduct(point);
        if (length == 0.0) {
            length = 1.0;
        }

        length = java::Math::sqrt(length);
        index = (length * frequency * textureUtilsRef->waveFrequency()[i]) + phase;
        sinValue = proceduralNoiseRef->cycloidal(index);

        scalar = sinValue * bumpAmount / textureUtilsRef->waveFrequency()[i];
        point = point.multiply(scalar / length / (double)numberOfWaves);
        *normalRef = normalRef->add(point);
    }
    *normalRef = (*normalRef).normalizedFast();
}

/**
[PERL1985].290 - Bumps: direct DNoise gradient-based normal perturbation (Bumpy Donut example).
Implements: normal += DNoise(point).
*/
void
BumpTextureFixture::bumps(
    double x, double y, double z, double bumpAmount, Vector3Dd *normalRef) const
{
    Vector3Dd bumpTurbulence;

    if (bumpAmount == 0.0) {
        return; // why are we here?
    }

    proceduralNoiseRef->differentialNoise(&bumpTurbulence, x, y, z); // Get Normal Displacement value
    bumpTurbulence = bumpTurbulence.multiply(bumpAmount);
    *normalRef = normalRef->add(bumpTurbulence); // Displace "normal"
    *normalRef = (*normalRef).normalizedFast(); // Normalize normal
}

/**
[PERL1985].290 - Dents: Noise() modulated DNoise() gradient perturbation.
Similar to bumps but uses Noise() to gate the amount of DNoise() perturbation.
*/
void
BumpTextureFixture::dents(
    double x, double y, double z, double bumpAmount, Vector3Dd *normalRef) const
{
    Vector3Dd stuccoTurbulence;
    double noise;

    if (bumpAmount == 0.0) {
        return; // Why are we here?
    }

    noise = proceduralNoiseRef->noise(x, y, z);

    noise = noise * noise * noise * bumpAmount;

    proceduralNoiseRef->differentialNoise(&stuccoTurbulence, x, y, z); // Get Normal Displacement value

    stuccoTurbulence = stuccoTurbulence.multiply(noise);
    *normalRef = normalRef->add(stuccoTurbulence); // Displace "normal"
    *normalRef = (*normalRef).normalizedFast(); // Normalize normal!
}

/**
[PERL1985].290,Appendix - Wrinkles: 1/f fractal composition of DNoise() over octaves.
Vector-valued turbulence: sum over octaves of |DNoise(p*scale)| / scale.
3-D surface iterative fractal derived from DTurbulence; from "The RenderMan Companion"
(Addison Wesley / Steve Upstill of Pixar, 1990) and the April 89 Byte RenderMan supplement.
*/
void
BumpTextureFixture::wrinkles(
    double x, double y, double z, double bumpAmount, Vector3Dd *normalRef) const
{
    int i;
    double scale = 1.0;
    Vector3Dd result;
    Vector3Dd value;

    if (bumpAmount == 0.0) {
        return; // Why are we here?
    }

    double rx = 0.0;
    double ry = 0.0;
    double rz = 0.0;

    for (i = 0; i < 10; scale *= 2.0, i++) {
        proceduralNoiseRef->differentialNoise(&value, x * scale, y * scale, z * scale); // scale
        rx += TextureUtils::fabsInline(value.x() / scale);
        ry += TextureUtils::fabsInline(value.y() / scale);
        rz += TextureUtils::fabsInline(value.z() / scale);
    }
    result = Vector3Dd(rx, ry, rz);

    result = result.multiply(bumpAmount);
    *normalRef = normalRef->add(result); // Displace "normal"
    *normalRef = (*normalRef).normalizedFast(); // Normalize normal!
}
