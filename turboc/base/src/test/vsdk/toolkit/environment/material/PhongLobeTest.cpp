#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/material/PhongLobe.h"
#include "vsdk/toolkit/environment/material/PhongTestSupport.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/environment/material/ScatteringFrame.h"

TEST(PhongLobeTest, NonDiffuseColorIsGlossyBelowTheSpecularThreshold) {
    // Action
    const PhongLobe glossy(ColorRgb(0.5, 0.25, 0.125), ColorRgb(0.1, 0.2, 0.3), 249.99);
    const ColorRgb diffuse = glossy.integrated(ScatteringComponent::DIFFUSE);
    const ColorRgb glossyPart = glossy.integrated(ScatteringComponent::GLOSSY);
    const ColorRgb specular = glossy.integrated(ScatteringComponent::SPECULAR);
    const ColorRgb all = glossy.integrated(ScatteringComponent::ALL);

    // Assert
    EXPECT_FALSE(glossy.isSpecular());
    expectColor(0.5, 0.25, 0.125, diffuse);
    expectColor(0.1, 0.2, 0.3, glossyPart);
    expectColor(0.0, 0.0, 0.0, specular);
    expectColor(0.5 + 0.1, 0.25 + 0.2, 0.125 + 0.3, all);
}

TEST(PhongLobeTest, NonDiffuseColorIsSpecularFromTheThresholdOn) {
    // Action
    const PhongLobe specular(ColorRgb(0.5, 0.25, 0.125), ColorRgb(0.1, 0.2, 0.3), PhongLobe::LOWEST_SPECULAR_EXPONENT);
    const ColorRgb glossy = specular.integrated(ScatteringComponent::GLOSSY);
    const ColorRgb specularPart = specular.integrated(ScatteringComponent::SPECULAR);
    const ColorRgb none = specular.integrated(ScatteringComponent::NONE);

    // Assert
    EXPECT_TRUE(specular.isSpecular());
    expectColor(0.0, 0.0, 0.0, glossy);
    expectColor(0.1, 0.2, 0.3, specularPart);
    expectColor(0.0, 0.0, 0.0, none);
}

TEST(PhongLobeTest, PureDiffuseEvaluatesToKdOverPiAndReflectsKd) {
    // 1. Arrange
    const PhongLobe lobe(ColorRgb(0.6, 0.3, 0.15), ColorRgb(0.0, 0.0, 0.0), 0.0);
    const Vector3Dd in = unit(0.2, 0.1, 1.0);

    // Action
    const ColorRgb above = lobe.reflectionEvaluate(in, unit(0.5, 0.5, 0.7), UP, ScatteringComponent::ALL);
    const ColorRgb below = lobe.reflectionEvaluate(in, unit(0.5, 0.5, -0.7), UP, ScatteringComponent::ALL);
    // Integrated reflectance: E[f cos / p] over cosine samples
    const ScatteringFrame frame(UP);
    double sum = 0.0;
    const unsigned long n = 4096;
    for ( unsigned long i = 0; i < n; i++ ) {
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

    // Action
    const ColorRgb peak = lobe.reflectionEvaluate(in, UP, UP, ScatteringComponent::GLOSSY);
    double density;
    double survival;
    lobe.reflectionDensity(in, UP, UP, ScatteringComponent::GLOSSY, &density, &survival);

    // Assert
    EXPECT_NEAR(0.5 * (ns + 2.0) / (2.0 * M_PI), peak.getR(), 1e-5);
    EXPECT_NEAR((ns + 1.0) / (2.0 * M_PI), density, 1e-4);
    EXPECT_NEAR(0.5, survival, 1e-7);

    // Action
    // The density integrates to 1 over the hemisphere (cosine-sampled estimate)
    const ScatteringFrame frame(UP);
    double integral = 0.0;
    const unsigned long n = 1UL << 16;
    for ( unsigned long i = 0; i < n; i++ ) {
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
    for ( unsigned long i = 0; i < 512; i++ ) {
        // Action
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

        // Assert
        EXPECT_NEAR(sampled, density, 1e-4 * (1.0 + density));
    }
    EXPECT_GT(produced, 400);
}

TEST(PhongLobeTest, RouletteAbsorbsAndDisabledComponentsSampleNothing) {
    // 1. Arrange
    const PhongLobe lobe(ColorRgb(0.3, 0.3, 0.3), ColorRgb(0.0, 0.0, 0.0), 0.0);
    const Vector3Dd in = UP;
    double density;

    // Action
    // Survival probability 0.3: a first variate above it is absorbed
    lobe.reflectionSample(in, UP, true, ScatteringComponent::ALL, 0.5, 0.5, &density);

    // Assert
    EXPECT_EQ(0.0, density);

    // Action
    // Below it the direction survives and the density is not divided by the survival
    const Vector3Dd out = lobe.reflectionSample(in, UP, true, ScatteringComponent::ALL, 0.15, 0.5, &density);

    // Assert
    EXPECT_NEAR(0.3 * scatteringArithmetic::dot(out, UP) / M_PI, density, 1e-6);

    // Action
    // Requested component absent: nothing scattered
    lobe.reflectionSample(in, UP, false, ScatteringComponent::GLOSSY, 0.1, 0.5, &density);

    // Assert
    EXPECT_EQ(0.0, density);

    // Action
    // Zero power lobe
    const PhongLobe black(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.0, 0.0, 0.0), 0.0);
    black.reflectionSample(in, UP, false, ScatteringComponent::ALL, 0.1, 0.5, &density);

    // Assert
    EXPECT_EQ(0.0, density);
}

TEST(PhongLobeTest, DiffuseTransmissionCrossesTheSurface) {
    // 1. Arrange
    const PhongLobe lobe(ColorRgb(0.5, 0.5, 0.5), ColorRgb(0.0, 0.0, 0.0), 0.0);
    const Vector3Dd in = UP;

    // Action
    const double transmitted = lobe.transmissionEvaluate(1.0, 1.5, in, unit(0.1, 0.0, -1.0), UP,
        ScatteringComponent::ALL).getR();
    const double onTheSameSide = lobe.transmissionEvaluate(1.0, 1.5, in, unit(0.1, 0.0, 1.0), UP,
        ScatteringComponent::ALL).getR();

    // Assert
    EXPECT_NEAR(0.5 / M_PI, transmitted, 1e-12);
    EXPECT_EQ(0.0, onTheSameSide);

    // Action
    double density;
    const Vector3Dd out = lobe.transmissionSample(1.0, 1.5, in, UP, false, ScatteringComponent::ALL, 0.3, 0.6, &density);
    double independent;
    double survival;
    lobe.transmissionDensity(1.0, 1.5, in, out, UP, ScatteringComponent::ALL, &independent, &survival);

    // Assert
    EXPECT_LT(scatteringArithmetic::dot(out, UP), 0.0);
    EXPECT_NEAR(density, -independent, 1e-6);  // RenderPark's diffuse transmission density is negative
}

VITRAL_TEST_MAIN()
