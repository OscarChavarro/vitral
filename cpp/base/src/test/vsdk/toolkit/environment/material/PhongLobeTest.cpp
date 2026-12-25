#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/material/ScatteringFrame.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/environment/material/PhongLobe.h"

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

}

TEST(PhongLobeTest, NonDiffuseColorIsGlossyBelowTheSpecularThreshold) {
    // 1. Arrange
    const PhongLobe glossy(ColorRgb(0.5, 0.25, 0.125), ColorRgb(0.1, 0.2, 0.3), 249.99);

    // Action
    const ColorRgb integrated1 = glossy.integrated(ScatteringComponent::DIFFUSE);
    const ColorRgb integrated2 = glossy.integrated(ScatteringComponent::GLOSSY);
    const ColorRgb integrated3 = glossy.integrated(ScatteringComponent::SPECULAR);
    const ColorRgb integrated4 = glossy.integrated(ScatteringComponent::ALL);

    // Assert
    EXPECT_FALSE(glossy.isSpecular());
    expectColor(0.5, 0.25, 0.125, integrated1);
    expectColor(0.1, 0.2, 0.3, integrated2);
    expectColor(0.0, 0.0, 0.0, integrated3);
    expectColor(0.5 + 0.1, 0.25 + 0.2, 0.125 + 0.3, integrated4);
}

TEST(PhongLobeTest, NonDiffuseColorIsSpecularFromTheThresholdOn) {
    // 1. Arrange
    const PhongLobe specular(ColorRgb(0.5, 0.25, 0.125), ColorRgb(0.1, 0.2, 0.3), PhongLobe::LOWEST_SPECULAR_EXPONENT);

    // Action
    const ColorRgb integrated1 = specular.integrated(ScatteringComponent::GLOSSY);
    const ColorRgb integrated2 = specular.integrated(ScatteringComponent::SPECULAR);
    const ColorRgb integrated3 = specular.integrated(ScatteringComponent::NONE);

    // Assert
    EXPECT_TRUE(specular.isSpecular());
    expectColor(0.0, 0.0, 0.0, integrated1);
    expectColor(0.1, 0.2, 0.3, integrated2);
    expectColor(0.0, 0.0, 0.0, integrated3);
}

TEST(PhongLobeTest, PureDiffuseEvaluatesToKdOverPiAndReflectsKd) {
    // 1. Arrange
    const PhongLobe lobe(ColorRgb(0.6, 0.3, 0.15), ColorRgb(0.0, 0.0, 0.0), 0.0);
    const Vector3Dd in = unit(0.2, 0.1, 1.0);
    // Integrated reflectance: E[f cos / p] over cosine samples
    const ScatteringFrame frame(UP);
    double sum = 0.0;
    const unsigned int n = 4096;

    // Action
    const ColorRgb above = lobe.reflectionEvaluate(in, unit(0.5, 0.5, 0.7), UP, ScatteringComponent::ALL);
    const ColorRgb below = lobe.reflectionEvaluate(in, unit(0.5, 0.5, -0.7), UP, ScatteringComponent::ALL);
    for ( unsigned int i = 0; i < n; i++ ) {
        double density;
        const Vector3Dd out = frame.sampleCosine((i + 0.5) / n, radicalInverse(i), &density);
        sum += lobe.reflectionEvaluate(in, out, UP, ScatteringComponent::ALL).getR()
            * scatteringArithmetic::dot(out, UP) / density;
    }

    // Assert
    EXPECT_NEAR(0.6 / M_PI, above.getR(), 1e-12);
    EXPECT_EQ(0.0, below.getR());
    EXPECT_NEAR(0.6, sum / n, 1e-3);
}

TEST(PhongLobeTest, GlossyEvaluationAndSamplingUseTheirOwnNormalizations) {
    // 1. Arrange
    // Evaluation peaks at Ks (Ns + 2) / (2 pi); the sampled density at (Ns + 1) / (2 pi)
    const double ns = 20.0;
    const PhongLobe lobe(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.5, 0.5, 0.5), ns);
    const Vector3Dd in = UP;
    double density;
    double survival;
    // The density integrates to 1 over the hemisphere (cosine-sampled estimate)
    const ScatteringFrame frame(UP);
    double integral = 0.0;
    const unsigned int n = 1 << 16;

    // Action
    const ColorRgb peak = lobe.reflectionEvaluate(in, UP, UP, ScatteringComponent::GLOSSY);
    lobe.reflectionDensity(in, UP, UP, ScatteringComponent::GLOSSY, &density, &survival);

    // Assert
    EXPECT_NEAR(0.5 * (ns + 2.0) / (2.0 * M_PI), peak.getR(), 1e-5);
    EXPECT_NEAR((ns + 1.0) / (2.0 * M_PI), density, 1e-4);
    EXPECT_NEAR(0.5, survival, 1e-7);

    // Action
    for ( unsigned int i = 0; i < n; i++ ) {
        double cosineDensity;
        const Vector3Dd out = frame.sampleCosine((i + 0.5) / n, radicalInverse(i), &cosineDensity);
        lobe.reflectionDensity(in, out, UP, ScatteringComponent::GLOSSY, &density, &survival);
        integral += density / cosineDensity;
    }

    // Assert
    EXPECT_NEAR(1.0, integral / n, 2e-2);
}

TEST(PhongLobeTest, SampledDensityMatchesTheIndependentDensity) {
    // 1. Arrange
    const PhongLobe mixture(ColorRgb(0.4, 0.3, 0.2), ColorRgb(0.2, 0.2, 0.2), 12.0);
    const Vector3Dd in = unit(0.4, -0.3, 0.8);
    int produced = 0;

    // Action / Assert
    for ( unsigned int i = 0; i < 512; i++ ) {
        double sampled;
        const Vector3Dd out = mixture.reflectionSample(
            in, UP, false, ScatteringComponent::ALL, (i + 0.5) / 512.0, radicalInverse(i), &sampled);
        if ( sampled == 0.0 ) {
            continue;
        }
        produced++;
        double density;
        double survival;
        mixture.reflectionDensity(in, out, UP, ScatteringComponent::ALL, &density, &survival);
        EXPECT_NEAR(sampled, density, 1e-4 * (1.0 + density));
    }

    // Assert
    EXPECT_GT(produced, 400);
}

TEST(PhongLobeTest, RouletteAbsorbsAndDisabledComponentsSampleNothing) {
    // 1. Arrange
    const PhongLobe lobe(ColorRgb(0.3, 0.3, 0.3), ColorRgb(0.0, 0.0, 0.0), 0.0);
    const Vector3Dd in = UP;
    double density;
    // Zero power lobe
    const PhongLobe black(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.0, 0.0, 0.0), 0.0);

    // Action
    // Survival probability 0.3: a first variate above it is absorbed
    lobe.reflectionSample(in, UP, true, ScatteringComponent::ALL, 0.5, 0.5, &density);

    // Assert
    EXPECT_EQ(0.0, density);

    // Action
    // Below it the direction survives and the density is not divided by the survival
    const Vector3Dd out = lobe.reflectionSample(in, UP, true, ScatteringComponent::ALL, 0.15, 0.5, &density);
    const double dot = scatteringArithmetic::dot(out, UP);

    // Assert
    EXPECT_NEAR(0.3 * dot / M_PI, density, 1e-6);

    // Action
    // Requested component absent: nothing scattered
    lobe.reflectionSample(in, UP, false, ScatteringComponent::GLOSSY, 0.1, 0.5, &density);

    // Assert
    EXPECT_EQ(0.0, density);

    // Action
    black.reflectionSample(in, UP, false, ScatteringComponent::ALL, 0.1, 0.5, &density);

    // Assert
    EXPECT_EQ(0.0, density);
}

TEST(PhongLobeTest, DiffuseTransmissionCrossesTheSurface) {
    // 1. Arrange
    const PhongLobe lobe(ColorRgb(0.5, 0.5, 0.5), ColorRgb(0.0, 0.0, 0.0), 0.0);
    const Vector3Dd in = UP;
    double density;
    double independent;
    double survival;

    // Action
    const ColorRgb transmitted1 = lobe.transmissionEvaluate(1.0, 1.5, in, unit(0.1, 0.0, -1.0), UP,
        ScatteringComponent::ALL);
    const ColorRgb transmitted2 = lobe.transmissionEvaluate(1.0, 1.5, in, unit(0.1, 0.0, 1.0), UP,
        ScatteringComponent::ALL);
    const Vector3Dd out = lobe.transmissionSample(1.0, 1.5, in, UP, false, ScatteringComponent::ALL, 0.3, 0.6, &density);
    const double dot = scatteringArithmetic::dot(out, UP);
    lobe.transmissionDensity(1.0, 1.5, in, out, UP, ScatteringComponent::ALL, &independent, &survival);

    // Assert
    EXPECT_NEAR(0.5 / M_PI, transmitted1.getR(), 1e-12);
    EXPECT_EQ(0.0, transmitted2.getR());
    EXPECT_LT(dot, 0.0);
    EXPECT_NEAR(density, -independent, 1e-6);
    // RenderPark's diffuse transmission density is negative
}


// Cases of `java/base/src/test/vsdk/toolkit/environment/material/PhongLobeTest.java`

namespace {

const ColorRgb BLACK(0, 0, 0);
const double AIR = 1.0;
const double GLASS = 1.5;

struct DensityAndSurvival {
    double density;
    double survival;
};

DensityAndSurvival reflectionDensity(
    const PhongLobe &lobe, const Vector3Dd &in, const Vector3Dd &out, const Vector3Dd &normal) {
    DensityAndSurvival result = {-1.0, -1.0};
    lobe.reflectionDensity(in, out, normal, ScatteringComponent::ALL, &result.density, &result.survival);
    return result;
}

DensityAndSurvival transmissionDensity(const PhongLobe &lobe, double inIndex, double outIndex,
    const Vector3Dd &in, const Vector3Dd &out, const Vector3Dd &normal) {
    DensityAndSurvival result = {-1.0, -1.0};
    lobe.transmissionDensity(
        inIndex, outIndex, in, out, normal, ScatteringComponent::ALL, &result.density, &result.survival);
    return result;
}

void expectSame(const DensityAndSurvival &expected, const DensityAndSurvival &actual) {
    EXPECT_EQ(expected.density, actual.density);
    EXPECT_EQ(expected.survival, actual.survival);
}

}

TEST(PhongLobeTest, given_aLobe_when_copyingIt_then_itsAttributesAreKept) {
    // 1. Arrange
    const PhongLobe lobe(ColorRgb(0.5, 0.25, 0.125), ColorRgb(0.1, 0.2, 0.3), 12.0);

    // Action
    const PhongLobe copy(lobe);

    // Assert
    expectColor(0.5, 0.25, 0.125, copy.getDiffuse());
    expectColor(0.1, 0.2, 0.3, copy.getNonDiffuse());
    EXPECT_EQ(12.0, copy.getExponent());
    expectColor(0.6, 0.45, 0.425, copy.integrated(ScatteringComponent::ALL));
}

// The evaluation is the largest along the refracted direction: Ks (Ns + 2) / (2 pi)
TEST(PhongLobeTest, given_aGlossyTransmission_when_evaluatingIt_then_itsPeakIsTheRefractedDirection) {
    // 1. Arrange
    const double exponent = 20.0;
    const PhongLobe lobe(BLACK, ColorRgb(0.5, 0.5, 0.5), exponent);
    const Vector3Dd in = unit(0.6, 0.0, 0.8);
    const double sinRefracted = 0.6 / GLASS;
    const Vector3Dd refracted = unit(-sinRefracted, 0.0, -std::sqrt(1 - sinRefracted * sinRefracted));

    // Action
    const ColorRgb peak = lobe.transmissionEvaluate(AIR, GLASS, in, refracted, UP, ScatteringComponent::ALL);
    const ColorRgb behind = lobe.transmissionEvaluate(AIR, GLASS, in, in, UP, ScatteringComponent::ALL);
    const ColorRgb notRequested =
        lobe.transmissionEvaluate(AIR, GLASS, in, refracted, UP, ScatteringComponent::DIFFUSE);

    // Assert
    EXPECT_NEAR(0.5 * (exponent + 2.0) / (2.0 * M_PI), peak.getR(), 1e-9);
    expectColor(0, 0, 0, behind);
    expectColor(0, 0, 0, notRequested);
}

TEST(PhongLobeTest, given_aGlossyTransmission_when_samplingIt_then_theDensityIsThatOfTheDirection) {
    // 1. Arrange
    const double power = 0.4;
    const PhongLobe lobe(BLACK, ColorRgb(power, power, power), 30.0);
    const Vector3Dd in = unit(0.4, -0.3, 0.8);

    for ( unsigned int i = 0; i < 256; i++ ) {
        const double x1 = (i + 0.5) / 256.0;
        const double x2 = radicalInverse(i);
        double sampled = 0.0;
        double withRoulette = 0.0;

        // Action
        const Vector3Dd out = lobe.transmissionSample(
            AIR, GLASS, in, UP, false, ScatteringComponent::ALL, x1, x2, &sampled);
        const Vector3Dd survivor = lobe.transmissionSample(
            AIR, GLASS, in, UP, true, ScatteringComponent::ALL, power * x1, x2, &withRoulette);
        const DensityAndSurvival expected = transmissionDensity(lobe, AIR, GLASS, in, out, UP);

        // Assert
        EXPECT_NEAR(expected.density, sampled, 1e-9 * (1 + expected.density));
        EXPECT_NEAR(power, expected.survival, 1e-12);
        EXPECT_NEAR(0.0, Vector3Dd::distance(out, survivor), 1e-6);
        EXPECT_NEAR(power * sampled, withRoulette, 1e-6 * (1 + sampled));
    }
}

// The diffuse part is chosen by the variates under its share of the power
TEST(PhongLobeTest, given_aMixedTransmission_when_samplingIt_then_bothPartsAddToTheDensity) {
    // 1. Arrange
    const PhongLobe lobe(ColorRgb(0.3, 0.3, 0.3), ColorRgb(0.1, 0.1, 0.1), 4.0);
    double density = 0.0;

    // Action
    const Vector3Dd out =
        lobe.transmissionSample(AIR, AIR, UP, UP, false, ScatteringComponent::ALL, 0.3, 0.6, &density);

    // Assert
    // Without a change of medium the refracted direction is that of the light
    const double cosine = -scatteringArithmetic::dot(out, UP);
    const double diffuse = cosine / M_PI;
    const double glossy = 5.0 * std::pow(cosine, 4.0) / (2.0 * M_PI);
    EXPECT_GT(cosine, 0.0);
    EXPECT_NEAR(0.75 * diffuse + 0.25 * glossy, density, 1e-9);
}

TEST(PhongLobeTest, given_nothingToScatter_when_samplingOrMeasuring_then_theDensityIsZero) {
    // 1. Arrange
    const PhongLobe black(BLACK, BLACK, 0.0);
    const PhongLobe gray(ColorRgb(0.3, 0.3, 0.3), BLACK, 0.0);
    const Vector3Dd down(0, 0, -1);
    const DensityAndSurvival zero = {0.0, 0.0};
    double nothing = 1.0;
    double absorbed = 1.0;

    // Action
    black.transmissionSample(AIR, GLASS, UP, UP, false, ScatteringComponent::ALL, 0.1, 0.5, &nothing);
    gray.transmissionSample(AIR, GLASS, UP, UP, true, ScatteringComponent::ALL, 0.5, 0.5, &absorbed);

    // Assert
    EXPECT_EQ(0.0, nothing);
    EXPECT_EQ(0.0, absorbed);
    expectSame(zero, reflectionDensity(black, UP, UP, UP));
    expectSame(zero, reflectionDensity(gray, UP, down, UP));
    expectSame(zero, transmissionDensity(black, AIR, GLASS, UP, down, UP));
    // It did not cross the surface
    expectSame(zero, transmissionDensity(gray, AIR, GLASS, UP, UP, UP));
}

// With the light on the other side of the normal, the densities are those of
// the opposite normal, and the media are swapped
TEST(PhongLobeTest, given_aLightBelowTheSurface_when_measuringTheDensity_then_theNormalIsTurned) {
    // 1. Arrange
    const PhongLobe lobe(ColorRgb(0.3, 0.3, 0.3), ColorRgb(0.2, 0.2, 0.2), 6.0);
    const Vector3Dd down(0, 0, -1);
    const Vector3Dd in = unit(0.2, 0.1, -0.9);
    const Vector3Dd reflected = unit(-0.3, 0.1, -0.8);
    const Vector3Dd transmitted = unit(-0.1, -0.1, 0.9);

    // Action
    const DensityAndSurvival reflection = reflectionDensity(lobe, in, reflected, UP);
    const DensityAndSurvival transmission = transmissionDensity(lobe, AIR, GLASS, in, transmitted, UP);

    // Assert
    EXPECT_GT(reflection.density, 0.0);
    expectSame(reflectionDensity(lobe, in, reflected, down), reflection);
    expectSame(transmissionDensity(lobe, GLASS, AIR, in, transmitted, down), transmission);
}

TEST(PhongLobeTest, given_aGrazingLight_when_theGlossySampleIsBelowTheSurface_then_itsDensityIsZero) {
    // 1. Arrange
    const PhongLobe lobe(BLACK, ColorRgb(0.5, 0.5, 0.5), 1.0);
    const Vector3Dd in = unit(1.0, 0.0, 0.01);
    int below = 0;

    for ( unsigned int i = 0; i < 64; i++ ) {
        double density = -1.0;

        // Action
        const Vector3Dd out = lobe.reflectionSample(
            in, UP, false, ScatteringComponent::ALL, (i + 0.5) / 64.0, radicalInverse(i), &density);

        // Assert
        if ( scatteringArithmetic::dot(out, UP) <= 0 ) {
            below++;
            EXPECT_EQ(0.0, density);
        } else {
            EXPECT_GT(density, 0.0);
        }
    }

    // Assert
    EXPECT_GE(below, 10);
    EXPECT_LE(below, 54);
}
