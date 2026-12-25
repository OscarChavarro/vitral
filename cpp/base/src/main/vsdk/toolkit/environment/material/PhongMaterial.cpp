#include <cstring>
#include "java/lang/Float.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include <cmath>
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/environment/material/ScatteringFrame.h"

static bool
isFiniteColor(const ColorRgb &color) {
    return java::Float::isFinite(static_cast<double>((color.getR() + color.getG() + color.getB()) / 3.0));
}

/// BORROW: `lobeRef`: valid during the call; never deleted here.
/// OWN (return): new object; the caller deletes it.
static const PhongLobe *
copyLobe(const PhongLobe *lobeRef) {
    return lobeRef != nullptr ? new PhongLobe(*lobeRef) : nullptr;
}

PhongMaterial::PhongMaterial(
    const char *inNameRef,
    const PhongLobe *inReflection,
    const PhongLobe *inTransmission,
    const PhongLobe *inEmission,
    const Texture *inTextureRef,
    const bool inSided):
    PhongMaterial(inNameRef, inReflection, inTransmission, inEmission, inTextureRef, inSided, 1.0, 0.0)
{
}

PhongMaterial::PhongMaterial(
    const char *inNameRef,
    const PhongLobe *inReflection,
    const PhongLobe *inTransmission,
    const PhongLobe *inEmission,
    const Texture *inTextureRef,
    const bool inSided,
    const double inRefractionIndexReal,
    const double inRefractionIndexImaginary):
    name(nullptr),
    sided(inSided),
    reflection(inReflection),
    transmission(inTransmission),
    emission(inEmission),
    textureRef(inTextureRef),
    storedRefractionIndexReal(inRefractionIndexReal),
    storedRefractionIndexImaginary(inRefractionIndexImaginary)
{
    /// BORROW: parameter `inNameRef`, string constant; valid in this function; never deleted here.
    const char *sourceRef = inNameRef != nullptr ? inNameRef : "";
    name = new char[strlen(sourceRef) + 1];
    strcpy(name, sourceRef);
}

PhongMaterial::~PhongMaterial() {
    delete[] name;
    delete reflection;
    delete transmission;
    delete emission;
}

ColorRgb
PhongMaterial::scatteredPower(int components, const Vector3Dd *textureCoordinateRef) const {
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;

    if ( textureRef != nullptr && (components & TEXTURED_COMPONENT) ) {
        if ( textureCoordinateRef == nullptr ) {
            Logger::reportMessage("PhongMaterial", Logger::WARNING, "scatteredPower", "Couldn't get texture coordinates");
        } else {
            const ColorRgb textureColor = textureRef->evaluateColor(textureCoordinateRef->x(), textureCoordinateRef->y());
            r += textureColor.getR();
            g += textureColor.getG();
            b += textureColor.getB();
        }
        components &= ~TEXTURED_COMPONENT;
    }

    if ( reflection != nullptr ) {
        const ColorRgb reflectance = reflection->integrated(ScatteringComponent::reflectionComponents(components));
        if ( !isFiniteColor(reflectance) ) {
            Logger::reportMessage("PhongMaterial", Logger::FATAL_ERROR, "scatteredPower", "Reflectance is not finite");
        }
        r += reflectance.getR();
        g += reflectance.getG();
        b += reflectance.getB();
    }

    if ( transmission != nullptr ) {
        const ColorRgb transmittance = transmission->integrated(ScatteringComponent::transmissionComponents(components));
        if ( !isFiniteColor(transmittance) ) {
            Logger::reportMessage("PhongMaterial", Logger::FATAL_ERROR, "scatteredPower", "Transmittance is not finite");
        }
        r += transmittance.getR();
        g += transmittance.getG();
        b += transmittance.getB();
    }

    return ColorRgb(r, g, b);
}

double
PhongMaterial::getGeometricRefractionIndex() const {
    const double real = getRefractionIndex();
    const double imaginary = getRefractionIndexImaginary();
    double f1 = real - 1.0;
    f1 = f1 * f1 + imaginary * imaginary;
    double f2 = real + 1.0;
    f2 = f2 * f2 + imaginary * imaginary;
    const double sqrtF = std::sqrt(f1 / f2);
    return (1.0 + sqrtF) / (1.0 - sqrtF);
}

ColorRgb
PhongMaterial::emittance(const int components) const {
    if ( emission == nullptr ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }
    return emission->integrated(components);
}

Material *
PhongMaterial::copy() const {
    return new PhongMaterial(name, copyLobe(reflection), copyLobe(transmission), copyLobe(emission), textureRef, sided,
        storedRefractionIndexReal, storedRefractionIndexImaginary);
}

Material *
PhongMaterial::translate(Vector3Dd * /*vector*/) {
    return this;
}

Material *
PhongMaterial::rotate(Vector3Dd * /*vector*/) {
    return this;
}

Material *
PhongMaterial::scale(Vector3Dd * /*vector*/) {
    return this;
}

namespace {

double
averageOf(const ColorRgb &color) {
    return (color.getR() + color.getG() + color.getB()) / 3.0;
}

// Scattering below which nothing is sampled (RenderPark's EPSILON)
const double NO_SCATTERING = 1e-6;

/** Refraction index of a medium in evaluation and sampling: 0 when unknown */
/// BORROW: `mediumRef`: valid during the call; never deleted here.
double
sampledIndex(const PhongMaterial *mediumRef) {
    return mediumRef != nullptr ? mediumRef->getRefractionIndex() : 0.0;
}

/** Refraction index of a medium in densityOf: vacuum when unknown */
/// BORROW: `mediumRef`: valid during the call; never deleted here.
double
densityIndex(const PhongMaterial *mediumRef) {
    return mediumRef != nullptr ? mediumRef->getRefractionIndex() : 1.0;
}

/** The part of the scattering a first variate chose */
enum SampledPart { TEXTURE_PART, REFLECTION_PART, TRANSMISSION_PART, ABSORPTION };

/** Direction sampled within the chosen part, and its density there (0 when none) */
/// BORROW: `reflectionRef`, `transmissionRef`, `densityRef`: valid during the call; never deleted
/// here.
Vector3Dd
sampleWithinPart(
    const SampledPart part,
    const PhongLobe *reflectionRef,
    const PhongLobe *transmissionRef,
    const Vector3Dd &normal,
    const Vector3Dd &in,
    const double inIndex,
    const double outIndex,
    const int reflectionComponents,
    const int transmissionComponents,
    const double x1,
    const double x2,
    double *densityRef)
{
    switch ( part ) {
        case TEXTURE_PART:
            return ScatteringFrame(normal).sampleCosine(x1, x2, densityRef);
        case REFLECTION_PART:
            if ( reflectionRef != nullptr ) {
                return reflectionRef->reflectionSample(in, normal, false, reflectionComponents, x1, x2, densityRef);
            }
            break;
        case TRANSMISSION_PART:
            if ( transmissionRef != nullptr ) {
                return transmissionRef->transmissionSample(
                    inIndex, outIndex, in, normal, false, transmissionComponents, x1, x2, densityRef);
            }
            break;
        case ABSORPTION:
            break;
    }
    *densityRef = 0.0;
    return Vector3Dd(0.0, 0.0, 0.0);
}

/** Density of the texture's diffuse scattering: cos / pi */
double
textureDensity(const Vector3Dd &out, const Vector3Dd &normal) {
    return scatteringArithmetic::dot(normal, out) / M_PI;
}

}

/** Texture color at the point; black without texture or texture coordinate (reported) */
ColorRgb
PhongMaterial::textureColor(const SurfaceShadingPoint &point) const {
    if ( textureRef == nullptr ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }
    if ( !point.hasTextureCoordinate() ) {
        Logger::reportMessage("PhongMaterial", Logger::WARNING, "textureColor", "Couldn't get texture coordinates");
        return ColorRgb(0.0, 0.0, 0.0);
    }
    return textureRef->evaluateColor(point.getTextureCoordinate().x(), point.getTextureCoordinate().y());
}

/**
Average albedos of the texture, of the reflection without the textured
component, and of the transmission, and the components left to each lobe
*/
void
PhongMaterial::samplingProbabilities(
    const SurfaceShadingPoint &point,
    int components,
    double *texturePartRef,
    double *reflectionPartRef,
    double *transmissionPartRef,
    int *reflectionComponentsRef,
    int *transmissionComponentsRef) const
{
    *texturePartRef = 0.0;
    if ( textureRef != nullptr && (components & TEXTURED_COMPONENT) ) {
        *texturePartRef = averageOf(textureColor(point));
        components &= ~TEXTURED_COMPONENT;
    }
    *reflectionComponentsRef = ScatteringComponent::reflectionComponents(components);
    *transmissionComponentsRef = ScatteringComponent::transmissionComponents(components);
    *reflectionPartRef = reflection != nullptr ? averageOf(reflection->integrated(*reflectionComponentsRef)) : 0.0;
    *transmissionPartRef = transmission != nullptr ? averageOf(transmission->integrated(*transmissionComponentsRef)) : 0.0;
}

ColorRgb
PhongMaterial::scatteringEvaluate(
    const SurfaceShadingPoint &point,
    const PhongMaterial *inMediumRef,
    const PhongMaterial *outMediumRef,
    const Vector3Dd &in,
    const Vector3Dd &out,
    int components) const
{
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;
    if ( !point.hasShadingNormal() ) {
        Logger::reportMessage("PhongMaterial", Logger::WARNING, "scatteringEvaluate", "Couldn't determine shading normal");
        return ColorRgb(r, g, b);
    }
    const Vector3Dd &normal = point.getShadingNormal();

    if ( textureRef != nullptr && (components & TEXTURED_COMPONENT) ) {
        const double textureValue = 1.0 / M_PI;
        const ColorRgb color = textureColor(point);
        r += textureValue * color.getR();
        g += textureValue * color.getG();
        b += textureValue * color.getB();
        components &= ~TEXTURED_COMPONENT;
    }

    if ( reflection != nullptr ) {
        const ColorRgb reflected = reflection->reflectionEvaluate(
            in, out, normal, ScatteringComponent::reflectionComponents(components));
        r += reflected.getR();
        g += reflected.getG();
        b += reflected.getB();
        if ( transmission != nullptr ) {
            const ColorRgb transmitted = transmission->transmissionEvaluate(
                sampledIndex(inMediumRef), sampledIndex(outMediumRef), in, out, normal,
                ScatteringComponent::transmissionComponents(components));
            r += transmitted.getR();
            g += transmitted.getG();
            b += transmitted.getB();
        } else {
            r += 0.0;
            g += 0.0;
            b += 0.0;
        }
    }
    return ColorRgb(r, g, b);
}

Vector3Dd
PhongMaterial::scatteringSample(
    const SurfaceShadingPoint &point,
    const PhongMaterial *inMediumRef,
    const PhongMaterial *outMediumRef,
    const Vector3Dd &in,
    const bool russianRoulette,
    const int components,
    double x1,
    const double x2,
    double *densityRef) const
{
    *densityRef = 0;
    if ( !point.hasShadingNormal() ) {
        Logger::reportMessage("PhongMaterial", Logger::WARNING, "scatteringSample", "Couldn't determine shading normal");
        return Vector3Dd(0.0, 0.0, 1.0);
    }
    const Vector3Dd &normal = point.getShadingNormal();

    double texturePart;
    double reflectionPart;
    double transmissionPart;
    int reflectionComponents;
    int transmissionComponents;
    samplingProbabilities(point, components, &texturePart, &reflectionPart, &transmissionPart,
        &reflectionComponents, &transmissionComponents);
    const double scattering = texturePart + reflectionPart + transmissionPart;
    if ( scattering < NO_SCATTERING ) {
        return Vector3Dd(0.0, 0.0, 0.0);
    }

    if ( !russianRoulette ) {
        // No absorption: the parts are normalized
        texturePart /= scattering;
        reflectionPart /= scattering;
        transmissionPart /= scattering;
    }

    // The first variate chooses the part, then is rescaled into [0, 1)
    SampledPart mode = ABSORPTION;
    if ( x1 < texturePart ) {
        mode = TEXTURE_PART;
        x1 /= texturePart;
    } else {
        x1 -= texturePart;
        if ( x1 < reflectionPart ) {
            mode = REFLECTION_PART;
            x1 /= reflectionPart;
        } else {
            x1 -= reflectionPart;
            if ( x1 < transmissionPart ) {
                mode = TRANSMISSION_PART;
                x1 /= transmissionPart;
            }
        }
    }

    const double inIndex = sampledIndex(inMediumRef);
    const double outIndex = sampledIndex(outMediumRef);

    double p;
    const Vector3Dd out = sampleWithinPart(
        mode, reflection, transmission, normal, in, inIndex, outIndex,
        reflectionComponents, transmissionComponents, x1, x2, &p);
    if ( mode == ABSORPTION ) {
        *densityRef = 0;
        return out;
    }
    if ( p < NO_SCATTERING ) {
        return out;
    }
    *densityRef = (mode == TEXTURE_PART ? texturePart : mode == REFLECTION_PART ? reflectionPart : transmissionPart) * p;

    // Density of the same direction through the parts not chosen
    if ( mode != TEXTURE_PART ) {
        p = textureDensity(out, normal);
        *densityRef += texturePart * p;
    }
    double survival;
    if ( mode != REFLECTION_PART ) {
        if ( reflection == nullptr ) {
            p = 0.0;
        } else {
            reflection->reflectionDensity(in, out, normal, reflectionComponents, &p, &survival);
        }
        *densityRef += reflectionPart * p;
    }
    if ( mode != TRANSMISSION_PART ) {
        if ( transmission == nullptr ) {
            p = 0.0;
        } else {
            transmission->transmissionDensity(inIndex, outIndex, in, out, normal, transmissionComponents, &p, &survival);
        }
        *densityRef += transmissionPart * p;
    }
    return out;
}

void
PhongMaterial::scatteringDensity(
    const SurfaceShadingPoint &point,
    const PhongMaterial *inMediumRef,
    const PhongMaterial *outMediumRef,
    const Vector3Dd &in,
    const Vector3Dd &out,
    const int components,
    double *densityRef,
    double *survivalRef) const
{
    *densityRef = *survivalRef = 0.0;
    if ( !point.hasShadingNormal() ) {
        Logger::reportMessage("PhongMaterial", Logger::WARNING, "scatteringDensity", "Couldn't determine shading normal");
        return;
    }
    const Vector3Dd &normal = point.getShadingNormal();

    double texturePart;
    double reflectionPart;
    double transmissionPart;
    int reflectionComponents;
    int transmissionComponents;
    samplingProbabilities(point, components, &texturePart, &reflectionPart, &transmissionPart,
        &reflectionComponents, &transmissionComponents);
    const double scattering = texturePart + reflectionPart + transmissionPart;
    if ( scattering < NO_SCATTERING ) {
        return;
    }
    *survivalRef = scattering;

    const double inIndex = densityIndex(inMediumRef);
    const double outIndex = densityIndex(outMediumRef);
    double p = textureDensity(out, normal);
    double pSurvival;
    *densityRef = texturePart * p;
    if ( reflection == nullptr ) {
        p = 0.0;
    } else {
        reflection->reflectionDensity(in, out, normal, reflectionComponents, &p, &pSurvival);
    }
    *densityRef += reflectionPart * p;
    if ( transmission == nullptr ) {
        p = 0.0;
    } else {
        transmission->transmissionDensity(inIndex, outIndex, in, out, normal, transmissionComponents, &p, &pSurvival);
    }
    *densityRef += transmissionPart * p;
    *densityRef /= scattering;
}

ColorRgb
PhongMaterial::scatteringEvaluateComponents(
    const SurfaceShadingPoint &point,
    const PhongMaterial *inMediumRef,
    const PhongMaterial *outMediumRef,
    const Vector3Dd &in,
    const Vector3Dd &out,
    const int components,
    ColorRgb *componentValuesRef) const
{
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;
    for ( int i = 0; i < 2 * ScatteringComponent::COMPONENTS_PER_LOBE; i++ ) {
        const int component = 1 << i;
        if ( components & component ) {
            componentValuesRef[i] = scatteringEvaluate(point, inMediumRef, outMediumRef, in, out, component);
            r += componentValuesRef[i].getR();
            g += componentValuesRef[i].getG();
            b += componentValuesRef[i].getB();
        } else {
            componentValuesRef[i] = ColorRgb(0.0, 0.0, 0.0);
        }
    }
    return ColorRgb(r, g, b);
}

ColorRgb
PhongMaterial::emissionEvaluate(
    const SurfaceShadingPoint *pointRef,
    const Vector3Dd &out,
    const int components,
    double *densityRef) const
{
    if ( densityRef != nullptr ) {
        *densityRef = 0.0;
    }
    if ( pointRef == nullptr || !pointRef->hasShadingNormal() ) {
        Logger::reportMessage("PhongMaterial", Logger::WARNING, "emissionEvaluate", "Couldn't determine shading normal");
        return ColorRgb(0.0, 0.0, 0.0);
    }
    const double cosL = scatteringArithmetic::dot(out, pointRef->getShadingNormal());
    if ( cosL < 0.0 || emission == nullptr ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }
    if ( components & ScatteringComponent::DIFFUSE ) {
        // kd = Kd / pi, with 1 / pi in single precision as RenderPark stores it
        const double toRadiance = 1.00 / static_cast<double>(M_PI);
        if ( densityRef != nullptr ) {
            *densityRef = cosL / M_PI;
        }
        return ColorRgb(
            0.0 + toRadiance * emission->getDiffuse().getR(),
            0.0 + toRadiance * emission->getDiffuse().getG(),
            0.0 + toRadiance * emission->getDiffuse().getB());
    }
    return ColorRgb(0.0, 0.0, 0.0);
}

Vector3Dd
PhongMaterial::emissionSample(
    const SurfaceShadingPoint *pointRef,
    const int components,
    const double xi1,
    const double xi2,
    ColorRgb *radianceRef,
    double *densityRef) const
{
    if ( radianceRef != nullptr ) {
        *radianceRef = ColorRgb(0.0, 0.0, 0.0);
    }
    if ( densityRef != nullptr ) {
        *densityRef = 0.0;
    }
    if ( !(components & ScatteringComponent::DIFFUSE) ) {
        return Vector3Dd(0.0, 0.0, 1.0);
    }
    if ( pointRef == nullptr || !pointRef->hasShadingNormal() ) {
        Logger::reportMessage("PhongMaterial", Logger::WARNING, "emissionSample", "Couldn't determine shading normal");
        return Vector3Dd(0.0, 0.0, 1.0);
    }
    double sampleDensity;
    const Vector3Dd direction = ScatteringFrame(pointRef->getShadingNormal()).sampleCosine(xi1, xi2, &sampleDensity);
    if ( densityRef != nullptr ) {
        *densityRef = sampleDensity;
    }
    if ( radianceRef != nullptr && emission != nullptr ) {
        const double toRadiance = 1.0 / static_cast<double>(M_PI);
        *radianceRef = ColorRgb(
            toRadiance * emission->getDiffuse().getR(),
            toRadiance * emission->getDiffuse().getG(),
            toRadiance * emission->getDiffuse().getB());
    }
    return direction;
}
