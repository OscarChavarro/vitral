#include <cmath>
#include <limits>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/environment/material/ScatteringFrame.h"

// Directions leave the surface (`in` back to the light), see PhongLobe.
// Directional functions of the Phong scattering model (plan step 2b of
// RenderPark's VITRAL alignment): conventions, normalization, sampling
// against density, roulette and component masks.

namespace {

void expectColor(double r, double g, double b, const ColorRgb &color) {
    EXPECT_DOUBLE_EQ(r, color.getR());
    EXPECT_DOUBLE_EQ(g, color.getG());
    EXPECT_DOUBLE_EQ(b, color.getB());
}

const Vector3Dd UP(0.0, 0.0, 1.0);

// A deterministic low-discrepancy pair: Hammersley points
double radicalInverse(unsigned int i) {
    double inverse = 0.0;
    double base = 0.5;
    while ( i != 0 ) {
        if ( i & 1U ) {
            inverse += base;
        }
        base *= 0.5;
        i >>= 1;
    }
    return inverse;
}

Vector3Dd unit(double x, double y, double z) {
    return scatteringArithmetic::normalize(Vector3Dd(x, y, z), 1e-6);
}

SurfaceShadingPoint pointWithNormal(const Vector3Dd &normal) {
    return SurfaceShadingPoint(normal, true, Vector3Dd(), false);
}

}

TEST(PhongMaterialTest, ScatteredPowerAddsReflectionAndTransmissionByComponent) {
    // 1. Arrange
    const PhongMaterial material(
        "glass",
        new PhongLobe(ColorRgb(0.5, 0.5, 0.5), ColorRgb(0.25, 0.25, 0.25), 10.0),
        new PhongLobe(ColorRgb(0.125, 0.0, 0.0), ColorRgb(0.0, 0.0, 0.0625), 300.0),
        nullptr,
        nullptr,
        true);

    // Action
    const ColorRgb scatteredPower1 =
        material.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, nullptr);
    const ColorRgb scatteredPower2 =
        material.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::TRANSMISSION_DIFFUSE, nullptr);
    const ColorRgb scatteredPower3 =
        material.scatteredPower(ScatteringComponent::TRANSMISSION_SPECULAR, nullptr);
    const ColorRgb emittance = material.emittance(ScatteringComponent::ALL);

    // Assert
    expectColor(0.5, 0.5, 0.5, scatteredPower1);
    expectColor(0.5 + 0.125, 0.5, 0.5, scatteredPower2);
    expectColor(0.0, 0.0, 0.0625, scatteredPower3);
    expectColor(0.0, 0.0, 0.0, emittance);
    EXPECT_FALSE(material.hasEmission());
    EXPECT_TRUE(material.isSided());
    EXPECT_STREQ("glass", material.getName());
}

TEST(PhongMaterialTest, TextureReplacesTheDiffuseReflection) {
    // 1. Arrange
    const unsigned char texel[3] = {255, 0, 51};
    const Texture texture(1, 1, 3, texel);
    const PhongMaterial material(
        "painted",
        new PhongLobe(ColorRgb(0.5, 0.5, 0.5), ColorRgb(0.25, 0.25, 0.25), 10.0),
        nullptr,
        nullptr,
        &texture,
        false);
    const Vector3Dd coordinate(0.5, 0.5, 0.0);

    // Action
    const ColorRgb textured = material.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, &coordinate);
    const ColorRgb expected = texture.evaluateColor(0.5, 0.5);
    const ColorRgb withGlossy = material.scatteredPower(
        ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::REFLECTION_GLOSSY, &coordinate);
    const ColorRgb scatteredPower =
        material.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, nullptr);

    // Assert
    expectColor(expected.getR(), expected.getG(), expected.getB(), textured);
    expectColor(expected.getR() + 0.25, expected.getG() + 0.25, expected.getB() + 0.25, withGlossy);
    expectColor(0.0, 0.0, 0.0, scatteredPower);
}

TEST(PhongMaterialTest, EmittanceAndDeepCopy) {
    // 1. Arrange
    const PhongMaterial light(
        "lamp",
        nullptr,
        nullptr,
        new PhongLobe(ColorRgb(10.0, 9.0, 8.0), ColorRgb(0.0, 0.0, 0.0), 0.0),
        nullptr,
        false);
    Material *copy = light.copy();
    const PhongMaterial *phongCopy = static_cast<const PhongMaterial *>(copy);

    // Action
    const ColorRgb emittance1 = light.emittance(ScatteringComponent::DIFFUSE);
    const ColorRgb scatteredPower =
        light.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, nullptr);
    const ColorRgb emittance2 = phongCopy->emittance(ScatteringComponent::DIFFUSE);

    // Assert
    expectColor(10.0, 9.0, 8.0, emittance1);
    expectColor(0.0, 0.0, 0.0, scatteredPower);
    EXPECT_NE(light.getEmission(), phongCopy->getEmission());
    expectColor(10.0, 9.0, 8.0, emittance2);
    EXPECT_STREQ("lamp", phongCopy->getName());

    // Action
    Material* translate = copy->translate(nullptr);

    // Assert
    EXPECT_EQ(copy, translate);
    delete copy;
}

TEST(PhongMaterialTest, SampledScatteringDensityMatchesScatteringDensity) {
    // 1. Arrange
    const PhongMaterial glass(
        "glass",
        new PhongLobe(ColorRgb(0.3, 0.3, 0.3), ColorRgb(0.2, 0.2, 0.2), 30.0),
        new PhongLobe(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.4, 0.4, 0.4), 30.0),
        nullptr, nullptr, false, 1.5, 0.0);
    const PhongMaterial air("air", nullptr, nullptr, nullptr, nullptr, false);
    const Vector3Dd in = unit(0.3, 0.2, 0.9);
    const int all = ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::REFLECTION_GLOSSY
        | ScatteringComponent::TRANSMISSION_GLOSSY;
    int produced = 0;

    // Action
    const SurfaceShadingPoint point = pointWithNormal(UP);

    // Assert
    EXPECT_FLOAT_EQ(1.5, glass.getRefractionIndex());
    EXPECT_FLOAT_EQ(1.0, air.getRefractionIndex());

    // Action / Assert
    for ( unsigned int i = 0; i < 512; i++ ) {
        double sampled;
        const Vector3Dd out = glass.scatteringSample(
            point, &air, &glass, in, false, all, (i + 0.5) / 512.0, radicalInverse(i), &sampled);
        if ( sampled == 0.0 ) {
            continue;
        }
        produced++;
        double density;
        double survival;
        glass.scatteringDensity(point, &air, &glass, in, out, all, &density, &survival);
        EXPECT_NEAR(sampled, density, 1e-4 * (1.0 + density));
        EXPECT_NEAR((0.3 + 0.2 + 0.4), survival, 1e-6);
    }

    // Assert
    EXPECT_GT(produced, 300);
}

TEST(PhongMaterialTest, GeometricRefractionIndexKeepsTheNormalIncidenceReflectance) {
    // 1. Arrange
    const PhongMaterial metal(
        "metal", nullptr,
        new PhongLobe(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.4, 0.4, 0.4), 30.0),
        nullptr, nullptr, false, 2.0, 1.0);
    const PhongMaterial glass(
        "glass", nullptr,
        new PhongLobe(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.4, 0.4, 0.4), 30.0),
        nullptr, nullptr, false, 1.5, 0.0);
    const PhongMaterial opaque("opaque", nullptr, nullptr, nullptr, nullptr, false, 2.0, 1.0);

    // Action
    const double metalIndex = metal.getGeometricRefractionIndex();
    const double glassIndex = glass.getGeometricRefractionIndex();
    const double opaqueIndex = opaque.getGeometricRefractionIndex();

    // Assert: |n - 1|^2 / |n + 1|^2 = 2 / 10 for n = 2 + i
    const double root = std::sqrt(0.2);
    EXPECT_DOUBLE_EQ((1.0 + root) / (1.0 - root), metalIndex);
    const double reflectance = (metalIndex - 1.0) * (metalIndex - 1.0) / ((metalIndex + 1.0) * (metalIndex + 1.0));
    EXPECT_NEAR(0.2, reflectance, 1e-12);
    EXPECT_NEAR(1.5, glassIndex, 1e-12);
    EXPECT_DOUBLE_EQ(1.0, opaqueIndex);
}

TEST(PhongMaterialTest, ComponentsSumToTheWholeEvaluation) {
    // 1. Arrange
    const PhongMaterial material(
        "plastic",
        new PhongLobe(ColorRgb(0.5, 0.4, 0.3), ColorRgb(0.2, 0.2, 0.2), 8.0),
        nullptr, nullptr, nullptr, false);
    const SurfaceShadingPoint point = pointWithNormal(UP);
    const Vector3Dd in = unit(0.2, 0.0, 1.0);
    const Vector3Dd out = unit(0.25, 0.05, 1.0);
    ColorRgb parts[6];

    // Action
    const ColorRgb sum = material.scatteringEvaluateComponents(
        point, nullptr, nullptr, in, out, ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::REFLECTION_GLOSSY, parts);
    const ColorRgb whole = material.scatteringEvaluate(
        point, nullptr, nullptr, in, out, ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::REFLECTION_GLOSSY);

    // Assert
    EXPECT_NEAR(whole.getR(), sum.getR(), 1e-12);
    EXPECT_NEAR(0.5 / M_PI, parts[0].getR(), 1e-12);
    EXPECT_EQ(0.0, parts[2].getR());
}

TEST(PhongMaterialTest, DiffuseEmission) {
    // 1. Arrange
    const PhongMaterial lamp(
        "lamp", nullptr, nullptr,
        new PhongLobe(ColorRgb(10.0, 10.0, 10.0), ColorRgb(0.0, 0.0, 0.0), 0.0),
        nullptr, false);
    const SurfaceShadingPoint point = pointWithNormal(UP);
    double density;
    ColorRgb sampledRadiance;

    // Action
    const ColorRgb radiance = lamp.emissionEvaluate(&point, unit(0.0, 0.6, 0.8), ScatteringComponent::DIFFUSE, &density);

    // Assert
    EXPECT_NEAR(10.0 / M_PI, radiance.getR(), 1e-5);
    EXPECT_NEAR(0.8 / M_PI, density, 1e-6);

    // Action
    const ColorRgb emittedRadiance =
        lamp.emissionEvaluate(&point, unit(0.0, 0.6, -0.8), ScatteringComponent::DIFFUSE, &density);
    const Vector3Dd out = lamp.emissionSample(&point, ScatteringComponent::DIFFUSE, 0.25, 0.5, &sampledRadiance, &density);
    const double dot = scatteringArithmetic::dot(out, UP);

    // Assert
    EXPECT_EQ(0.0, emittedRadiance.getR());
    EXPECT_NEAR(dot / M_PI, density, 1e-6);
    EXPECT_NEAR(radiance.getR(), sampledRadiance.getR(), 1e-12);
}


// Cases of `java/base/src/test/vsdk/toolkit/environment/material/PhongMaterialTest.java`

namespace {

const ColorRgb BLACK(0, 0, 0);
const int EVERY_COMPONENT = 63;

ColorRgb gray(double level) {
    return ColorRgb(level, level, level);
}

// The materials own their lobes
PhongLobe *diffuseLobe(double level) {
    return new PhongLobe(gray(level), BLACK, 0.0);
}

PhongLobe *glossyLobe(double level) {
    return new PhongLobe(BLACK, gray(level), 10.0);
}

const unsigned char PAINT[3] = {102, 102, 102};

SurfaceShadingPoint texturedPoint() {
    return SurfaceShadingPoint(UP, true, Vector3Dd(0.5, 0.5, 0), true);
}

}

TEST(PhongMaterialTest, given_aMaterial_when_readingIt_then_itHasWhatItWasBuiltWith) {
    // 1. Arrange
    const Texture texture(1, 1, 3, PAINT);
    const PhongLobe *reflection = diffuseLobe(0.1);
    const PhongLobe *transmission = diffuseLobe(0.2);

    // Action
    const PhongMaterial glass("painted", reflection, transmission, nullptr, &texture, false, 1.5, 0.25);
    const PhongMaterial opaque("painted", diffuseLobe(0.1), nullptr, nullptr, &texture, false, 1.5, 0.25);
    const PhongMaterial unnamed(nullptr, nullptr, nullptr, nullptr, nullptr, true);

    // Assert
    EXPECT_EQ(reflection, glass.getReflection());
    EXPECT_EQ(transmission, glass.getTransmission());
    EXPECT_TRUE(glass.isTextured());
    EXPECT_EQ(&texture, glass.getTexture());
    EXPECT_EQ(1.5, glass.getRefractionIndex());
    EXPECT_EQ(0.25, glass.getRefractionIndexImaginary());
    // Without transmission it is the vacuum, but the index is kept
    EXPECT_EQ(1.0, opaque.getRefractionIndex());
    EXPECT_EQ(0.0, opaque.getRefractionIndexImaginary());
    EXPECT_EQ(1.5, opaque.getStoredRefractionIndexReal());
    EXPECT_EQ(0.25, opaque.getStoredRefractionIndexImaginary());
    EXPECT_STREQ("", unnamed.getName());
    EXPECT_FALSE(unnamed.isTextured());
}

TEST(PhongMaterialTest, given_aMaterial_when_copyingOrTransformingIt_then_theTextureIsShared) {
    // 1. Arrange
    const Texture texture(1, 1, 3, PAINT);
    PhongMaterial material("painted", diffuseLobe(0.1), diffuseLobe(0.2), nullptr, &texture, false, 1.5, 0.25);
    Vector3Dd vector(1, 2, 3);

    // Action
    Material *copy = material.copy();
    const PhongMaterial *phongCopy = static_cast<const PhongMaterial *>(copy);

    // Assert
    EXPECT_EQ(&texture, phongCopy->getTexture());
    EXPECT_NE(material.getTransmission(), phongCopy->getTransmission());
    EXPECT_EQ(1.5, phongCopy->getRefractionIndex());
    EXPECT_EQ(&material, material.rotate(&vector));
    EXPECT_EQ(&material, material.scale(&vector));
    delete copy;
}

TEST(PhongMaterialTest, given_lobesThatAreNotFinite_when_askingForThePower_then_itIsReported) {
    // 1. Arrange
    const double infinity = std::numeric_limits<double>::infinity();
    const PhongMaterial reflector("broken", diffuseLobe(infinity), nullptr, nullptr, nullptr, false);
    const PhongMaterial transmitter("broken", nullptr, diffuseLobe(infinity), nullptr, nullptr, false);
    const bool withSystemExit = Logger::isWithSystemExit();
    Logger::setWithSystemExit(false);

    // Action / Assert
    EXPECT_THROW(reflector.scatteredPower(EVERY_COMPONENT, nullptr), VSDKFatalException);
    EXPECT_THROW(transmitter.scatteredPower(EVERY_COMPONENT, nullptr), VSDKFatalException);
    Logger::setWithSystemExit(withSystemExit);
}

TEST(PhongMaterialTest, given_aTexturedMaterial_when_evaluatingIt_then_theTextureScattersAsADiffuseReflector) {
    // 1. Arrange
    const Texture texture(1, 1, 3, PAINT);
    const PhongMaterial material("painted", diffuseLobe(0.7), nullptr, nullptr, &texture, false, 1.5, 0.25);
    const Vector3Dd out = unit(0.1, 0.2, 0.9);

    // Action
    const ColorRgb textured = material.scatteringEvaluate(
        texturedPoint(), nullptr, nullptr, UP, out, ScatteringComponent::REFLECTION_DIFFUSE);
    const ColorRgb withoutCoordinate = material.scatteringEvaluate(
        pointWithNormal(UP), nullptr, nullptr, UP, out, ScatteringComponent::REFLECTION_DIFFUSE);

    // Assert: 102 is 0.4 of the range
    EXPECT_NEAR(0.4 / M_PI, textured.getR(), 1e-12);
    expectColor(0, 0, 0, withoutCoordinate);
}

// The media of null have the index 0 on evaluation, so both are the same one
TEST(PhongMaterialTest, given_aGlassInTheSameMedium_when_evaluatingIt_then_theTransmissionIsAdded) {
    // 1. Arrange
    const PhongMaterial glass("glass", diffuseLobe(0.1), diffuseLobe(0.4), nullptr, nullptr, false, 1.5, 0.0);
    const PhongMaterial withoutReflection("glass", nullptr, diffuseLobe(0.4), nullptr, nullptr, false);
    const SurfaceShadingPoint point = pointWithNormal(UP);
    const Vector3Dd down(0, 0, -1);

    // Action
    const ColorRgb through = glass.scatteringEvaluate(point, &glass, &glass, UP, down, EVERY_COMPONENT);
    const ColorRgb back = glass.scatteringEvaluate(point, &glass, &glass, UP, UP, EVERY_COMPONENT);
    const ColorRgb ignored =
        withoutReflection.scatteringEvaluate(point, &glass, &glass, UP, down, EVERY_COMPONENT);

    // Assert
    EXPECT_NEAR(0.4 / M_PI, through.getR(), 1e-12);
    EXPECT_NEAR(0.1 / M_PI, back.getR(), 1e-12);
    expectColor(0, 0, 0, ignored);
}

TEST(PhongMaterialTest, given_aTexturedGlossyMaterial_when_samplingIt_then_theDensityIsThatOfTheDirection) {
    // 1. Arrange
    const Texture texture(1, 1, 3, PAINT);
    const PhongMaterial material("painted", glossyLobe(0.25), nullptr, nullptr, &texture, false, 1.5, 0.25);
    const SurfaceShadingPoint point = texturedPoint();
    const Vector3Dd in = unit(0.1, 0.2, 0.9);
    const double scattering = 0.4 + 0.25;
    int produced = 0;

    for ( unsigned int i = 0; i < 256; i++ ) {
        const double x1 = (i + 0.5) / 256.0;
        const double x2 = radicalInverse(i);
        double sampled = 0.0;
        double withRoulette = 0.0;
        double density = 0.0;
        double survival = 0.0;

        // Action
        const Vector3Dd out = material.scatteringSample(
            point, nullptr, nullptr, in, false, EVERY_COMPONENT, x1, x2, &sampled);
        material.scatteringSample(
            point, nullptr, nullptr, in, true, EVERY_COMPONENT, scattering * x1, x2, &withRoulette);
        if ( sampled == 0.0 ) {
            continue;
        }
        produced++;
        material.scatteringDensity(point, nullptr, nullptr, in, out, EVERY_COMPONENT, &density, &survival);

        // Assert
        EXPECT_NEAR(density, sampled, 1e-9 * (1 + density));
        EXPECT_NEAR(scattering, survival, 1e-12);
        EXPECT_NEAR(scattering * sampled, withRoulette, 1e-6 * (1 + sampled));
    }

    // Assert
    EXPECT_GT(produced, 200);
}

TEST(PhongMaterialTest, given_aTransmissionAlone_when_samplingIt_then_theDirectionCrossesTheSurface) {
    // 1. Arrange
    const PhongMaterial material("film", nullptr, glossyLobe(0.5), nullptr, nullptr, false, 1.5, 0.0);
    const SurfaceShadingPoint point = pointWithNormal(UP);
    double sampled = 0.0;
    double density = 0.0;
    double survival = 0.0;

    // Action
    const Vector3Dd out = material.scatteringSample(
        point, &material, &material, UP, false, EVERY_COMPONENT, 0.4, 0.3, &sampled);
    material.scatteringDensity(point, &material, &material, UP, out, EVERY_COMPONENT, &density, &survival);

    // Assert
    EXPECT_LT(scatteringArithmetic::dot(out, UP), 0.0);
    EXPECT_GT(sampled, 0.0);
    EXPECT_NEAR(sampled, density, 1e-9);
    EXPECT_NEAR(0.5, survival, 1e-12);
}

TEST(PhongMaterialTest, given_nothingToScatter_when_samplingOrMeasuring_then_theDensityIsZero) {
    // 1. Arrange
    const PhongMaterial black("black", nullptr, nullptr, nullptr, nullptr, false);
    const PhongMaterial dim("gray", diffuseLobe(0.3), nullptr, nullptr, nullptr, false);
    const SurfaceShadingPoint point = pointWithNormal(UP);
    double nothing = 1.0;
    double absorbed = 1.0;
    double density = 1.0;
    double survival = 1.0;

    // Action
    black.scatteringSample(point, nullptr, nullptr, UP, false, EVERY_COMPONENT, 0.1, 0.5, &nothing);
    dim.scatteringSample(point, nullptr, nullptr, UP, true, EVERY_COMPONENT, 0.5, 0.5, &absorbed);
    black.scatteringDensity(point, nullptr, nullptr, UP, UP, EVERY_COMPONENT, &density, &survival);

    // Assert
    EXPECT_EQ(0.0, nothing);
    EXPECT_EQ(0.0, absorbed);
    EXPECT_EQ(0.0, density);
    EXPECT_EQ(0.0, survival);
}

TEST(PhongMaterialTest, given_aGrazingLight_when_theSampleIsBelowTheSurface_then_itsDensityIsZero) {
    // 1. Arrange
    const PhongMaterial material("grazed", new PhongLobe(BLACK, gray(0.5), 1.0), nullptr, nullptr, nullptr, false);
    const Vector3Dd in = unit(1.0, 0.0, 0.01);
    int below = 0;

    for ( unsigned int i = 0; i < 64; i++ ) {
        double density = -1.0;

        // Action
        const Vector3Dd out = material.scatteringSample(pointWithNormal(UP), nullptr, nullptr, in, false,
            EVERY_COMPONENT, (i + 0.5) / 64.0, radicalInverse(i), &density);

        // Assert
        if ( scatteringArithmetic::dot(out, UP) <= 0 ) {
            below++;
            EXPECT_EQ(0.0, density);
        }
    }

    // Assert
    EXPECT_GT(below, 0);
}

TEST(PhongMaterialTest, given_aPointWithoutNormal_when_shadingIt_then_nothingIsScatteredNorEmitted) {
    // 1. Arrange
    const PhongMaterial material("lamp", diffuseLobe(0.5), nullptr, diffuseLobe(3.0), nullptr, false);
    const SurfaceShadingPoint point(UP, false, Vector3Dd(), false);
    double sampled = 1.0;
    double density = 1.0;
    double survival = 1.0;
    double emitted = 1.0;
    double emissionSampled = 1.0;
    ColorRgb radiance = gray(1);

    // Action
    const ColorRgb scattered = material.scatteringEvaluate(point, nullptr, nullptr, UP, UP, EVERY_COMPONENT);
    material.scatteringSample(point, nullptr, nullptr, UP, false, EVERY_COMPONENT, 0.1, 0.5, &sampled);
    material.scatteringDensity(point, nullptr, nullptr, UP, UP, EVERY_COMPONENT, &density, &survival);
    const ColorRgb emission = material.emissionEvaluate(&point, UP, ScatteringComponent::ALL, &emitted);
    const ColorRgb withoutPoint = material.emissionEvaluate(nullptr, UP, ScatteringComponent::ALL, nullptr);
    const Vector3Dd direction =
        material.emissionSample(&point, ScatteringComponent::ALL, 0.1, 0.5, &radiance, &emissionSampled);
    const Vector3Dd withoutPointDirection =
        material.emissionSample(nullptr, ScatteringComponent::ALL, 0.1, 0.5, nullptr, nullptr);

    // Assert
    expectColor(0, 0, 0, scattered);
    expectColor(0, 0, 0, emission);
    expectColor(0, 0, 0, withoutPoint);
    expectColor(0, 0, 0, radiance);
    EXPECT_EQ(0.0, sampled);
    EXPECT_EQ(0.0, density);
    EXPECT_EQ(0.0, survival);
    EXPECT_EQ(0.0, emitted);
    EXPECT_EQ(0.0, emissionSampled);
    EXPECT_TRUE(direction == UP);
    EXPECT_TRUE(withoutPointDirection == UP);
}

TEST(PhongMaterialTest, given_onlyADiffuseEmission_when_askingForOtherComponents_then_nothingIsEmitted) {
    // 1. Arrange
    const PhongMaterial lamp("lamp", nullptr, nullptr, diffuseLobe(3.0), nullptr, false);
    const PhongMaterial dark("dark", nullptr, nullptr, nullptr, nullptr, false);
    const SurfaceShadingPoint point = pointWithNormal(UP);
    double density = 1.0;
    double sampled = 1.0;
    ColorRgb radiance = gray(1);
    ColorRgb darkRadiance = gray(1);

    // Action
    const ColorRgb glossy = lamp.emissionEvaluate(&point, UP, ScatteringComponent::GLOSSY, &density);
    lamp.emissionSample(&point, ScatteringComponent::GLOSSY, 0.1, 0.5, &radiance, &sampled);
    const ColorRgb darkEmission = dark.emissionEvaluate(&point, UP, ScatteringComponent::ALL, nullptr);
    dark.emissionSample(&point, ScatteringComponent::ALL, 0.1, 0.5, &darkRadiance, nullptr);

    // Assert
    expectColor(0, 0, 0, glossy);
    EXPECT_EQ(0.0, density);
    EXPECT_EQ(0.0, sampled);
    expectColor(0, 0, 0, radiance);
    expectColor(0, 0, 0, darkEmission);
    expectColor(0, 0, 0, darkRadiance);
}

TEST(PhongMaterialTest, given_aLamp_when_theHoldersAreNull_then_theEmissionIsTheSame) {
    // 1. Arrange
    const PhongMaterial lamp("lamp", nullptr, nullptr, diffuseLobe(3.0), nullptr, false);
    const SurfaceShadingPoint point = pointWithNormal(UP);
    double density = 0.0;

    // Action
    const ColorRgb radiance = lamp.emissionEvaluate(&point, UP, ScatteringComponent::DIFFUSE, nullptr);
    const Vector3Dd expected =
        lamp.emissionSample(&point, ScatteringComponent::DIFFUSE, 0.2, 0.4, nullptr, &density);
    const Vector3Dd direction =
        lamp.emissionSample(&point, ScatteringComponent::DIFFUSE, 0.2, 0.4, nullptr, nullptr);

    // Assert
    EXPECT_NEAR(3.0 / M_PI, radiance.getR(), 1e-12);
    EXPECT_TRUE(expected == direction);
    EXPECT_GT(density, 0.0);
}
