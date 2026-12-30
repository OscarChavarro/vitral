package vsdk.toolkit.environment.material;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.environment.material.PhongTestSupport.UP;
import static vsdk.toolkit.environment.material.PhongTestSupport.expectColor;
import static vsdk.toolkit.environment.material.PhongTestSupport.radicalInverse;
import static vsdk.toolkit.environment.material.PhongTestSupport.unit;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/material/PhongLobeTest.cpp`;
the test methods whose name is that of a cpp test are its port.
*/
class PhongLobeTest
{
    @Test
    void NonDiffuseColorIsGlossyBelowTheSpecularThreshold()
    {
        // 1. Arrange
        final PhongLobe glossy = new PhongLobe(new ColorRgb(0.5, 0.25, 0.125), new ColorRgb(0.1, 0.2, 0.3), 249.99);

        // Action
        final ColorRgb diffuseColor = glossy.integrated(ScatteringComponent.DIFFUSE);
        final ColorRgb glossyColor = glossy.integrated(ScatteringComponent.GLOSSY);
        final ColorRgb specularColor = glossy.integrated(ScatteringComponent.SPECULAR);
        final ColorRgb allColor = glossy.integrated(ScatteringComponent.ALL);

        // Assert
        expectFalse(glossy.isSpecular());
        expectColor(0.5, 0.25, 0.125, diffuseColor);
        expectColor(0.1, 0.2, 0.3, glossyColor);
        expectColor(0.0, 0.0, 0.0, specularColor);
        expectColor(0.5 + 0.1, 0.25 + 0.2, 0.125 + 0.3, allColor);
    }

    @Test
    void NonDiffuseColorIsSpecularFromTheThresholdOn()
    {
        // 1. Arrange
        final PhongLobe specular = new PhongLobe(new ColorRgb(0.5, 0.25, 0.125), new ColorRgb(0.1, 0.2, 0.3), PhongLobe.LOWEST_SPECULAR_EXPONENT);

        // Action
        final ColorRgb glossyColor = specular.integrated(ScatteringComponent.GLOSSY);
        final ColorRgb specularColor = specular.integrated(ScatteringComponent.SPECULAR);
        final ColorRgb noneColor = specular.integrated(ScatteringComponent.NONE);

        // Assert
        expectTrue(specular.isSpecular());
        expectColor(0.0, 0.0, 0.0, glossyColor);
        expectColor(0.1, 0.2, 0.3, specularColor);
        expectColor(0.0, 0.0, 0.0, noneColor);
    }

    @Test
    void PureDiffuseEvaluatesToKdOverPiAndReflectsKd()
    {
        // 1. Arrange
        final PhongLobe lobe = new PhongLobe(new ColorRgb(0.6, 0.3, 0.15), new ColorRgb(0.0, 0.0, 0.0), 0.0);
        final Vector3Dd in = unit(0.2, 0.1, 1.0);
        // Integrated reflectance: E[f cos / p] over cosine samples
        final ScatteringFrame frame = new ScatteringFrame(UP);
        double sum = 0.0;
        final int n = 4096;

        // Action
        final ColorRgb above = lobe.reflectionEvaluate(in, unit(0.5, 0.5, 0.7), UP, ScatteringComponent.ALL);
        final ColorRgb below = lobe.reflectionEvaluate(in, unit(0.5, 0.5, -0.7), UP, ScatteringComponent.ALL);
        for ( int i = 0; i < n; i++ ) {
            double[] density = {0.0};
            final Vector3Dd out = frame.sampleCosine((i + 0.5) / n, radicalInverse(i), density);
            sum += lobe.reflectionEvaluate(in, out, UP, ScatteringComponent.ALL).getR()
                * ScatteringArithmetic.dot(out, UP) / density[0];
        }

        // Assert
        expectNear(0.6 / Math.PI, above.getR(), 1e-12);
        expectEq(0.0, below.getR());
        expectNear(0.6, sum / n, 1e-3);
    }

    @Test
    void GlossyEvaluationAndSamplingUseTheirOwnNormalizations()
    {
        // 1. Arrange
        // Evaluation peaks at Ks (Ns + 2) / (2 pi); the sampled density at (Ns + 1) / (2 pi)
        final double ns = 20.0;
        final PhongLobe lobe = new PhongLobe(new ColorRgb(0.0, 0.0, 0.0), new ColorRgb(0.5, 0.5, 0.5), ns);
        final Vector3Dd in = UP;
        double[] density = {0.0};
        double[] survival = {0.0};
        double integral = 0.0;
        final int n = 1 << 16;

        // Action
        final ColorRgb peak = lobe.reflectionEvaluate(in, UP, UP, ScatteringComponent.GLOSSY);
        lobe.reflectionDensity(in, UP, UP, ScatteringComponent.GLOSSY, density, survival);

        // Assert
        expectNear(0.5 * (ns + 2.0) / (2.0 * Math.PI), peak.getR(), 1e-5);
        expectNear((ns + 1.0) / (2.0 * Math.PI), density[0], 1e-4);
        expectNear(0.5, survival[0], 1e-7);

        // Action
        // The density integrates to 1 over the hemisphere (cosine-sampled estimate)
        final ScatteringFrame frame = new ScatteringFrame(UP);
        for ( int i = 0; i < n; i++ ) {
            double[] cosineDensity = {0.0};
            final Vector3Dd out = frame.sampleCosine((i + 0.5) / n, radicalInverse(i), cosineDensity);
            lobe.reflectionDensity(in, out, UP, ScatteringComponent.GLOSSY, density, survival);
            integral += density[0] / cosineDensity[0];
        }

        // Assert
        expectNear(1.0, integral / n, 2e-2);
    }

    @Test
    void SampledDensityMatchesTheIndependentDensity()
    {
        // 1. Arrange
        final PhongLobe mixture = new PhongLobe(new ColorRgb(0.4, 0.3, 0.2), new ColorRgb(0.2, 0.2, 0.2), 12.0);
        final Vector3Dd in = unit(0.4, -0.3, 0.8);
        int produced = 0;

        for ( int i = 0; i < 512; i++ ) {
            double[] sampled = {0.0};
            double[] density = {0.0};
            double[] survival = {0.0};

            // Action
            final Vector3Dd out = mixture.reflectionSample(
                in, UP, false, ScatteringComponent.ALL, (i + 0.5) / 512.0, radicalInverse(i), sampled);
            if ( sampled[0] == 0.0 ) {
                continue;
            }
            produced++;
            mixture.reflectionDensity(in, out, UP, ScatteringComponent.ALL, density, survival);

            // Assert
            expectNear(sampled[0], density[0], 1e-4 * (1.0 + density[0]));
        }

        // Assert
        expectGt(produced, 400);
    }

    @Test
    void RouletteAbsorbsAndDisabledComponentsSampleNothing()
    {
        // 1. Arrange
        final PhongLobe lobe = new PhongLobe(new ColorRgb(0.3, 0.3, 0.3), new ColorRgb(0.0, 0.0, 0.0), 0.0);
        final Vector3Dd in = UP;
        double[] density = {0.0};

        // Action
        // Survival probability 0.3: a first variate above it is absorbed
        lobe.reflectionSample(in, UP, true, ScatteringComponent.ALL, 0.5, 0.5, density);

        // Assert
        expectEq(0.0, density[0]);

        // Action
        // Below it the direction survives and the density is not divided by the survival
        final Vector3Dd out = lobe.reflectionSample(in, UP, true, ScatteringComponent.ALL, 0.15, 0.5, density);

        // Assert
        expectNear(0.3 * ScatteringArithmetic.dot(out, UP) / Math.PI, density[0], 1e-6);

        // Action
        // Requested component absent: nothing scattered
        lobe.reflectionSample(in, UP, false, ScatteringComponent.GLOSSY, 0.1, 0.5, density);

        // Assert
        expectEq(0.0, density[0]);

        // Action
        // Zero power lobe
        final PhongLobe black = new PhongLobe(new ColorRgb(0.0, 0.0, 0.0), new ColorRgb(0.0, 0.0, 0.0), 0.0);
        black.reflectionSample(in, UP, false, ScatteringComponent.ALL, 0.1, 0.5, density);

        // Assert
        expectEq(0.0, density[0]);
    }

    @Test
    void DiffuseTransmissionCrossesTheSurface()
    {
        // 1. Arrange
        final PhongLobe lobe = new PhongLobe(new ColorRgb(0.5, 0.5, 0.5), new ColorRgb(0.0, 0.0, 0.0), 0.0);
        final Vector3Dd in = UP;
        double[] density = {0.0};
        double[] independent = {0.0};
        double[] survival = {0.0};

        // Action
        final ColorRgb firstTransmission =
            lobe.transmissionEvaluate(1.0, 1.5, in, unit(0.1, 0.0, -1.0), UP,
            ScatteringComponent.ALL);
        final ColorRgb secondTransmission =
            lobe.transmissionEvaluate(1.0, 1.5, in, unit(0.1, 0.0, 1.0), UP,
            ScatteringComponent.ALL);
        final Vector3Dd out = lobe.transmissionSample(1.0, 1.5, in, UP, false, ScatteringComponent.ALL, 0.3, 0.6, density);
        lobe.transmissionDensity(1.0, 1.5, in, out, UP, ScatteringComponent.ALL, independent, survival);

        // Assert
        expectNear(0.5 / Math.PI, firstTransmission.getR(), 1e-12);
        expectEq(0.0, secondTransmission.getR());
        expectLt(ScatteringArithmetic.dot(out, UP), 0.0);
        expectNear(density[0], -independent[0], 1e-6);  // RenderPark's diffuse transmission density is negative
    }

    private static final ColorRgb BLACK = new ColorRgb(0, 0, 0);
    private static final double AIR = 1.0;
    private static final double GLASS = 1.5;

    private static double[] reflectionDensity(PhongLobe lobe, Vector3Dd in, Vector3Dd out, Vector3Dd normal)
    {
        double[] density = {-1.0};
        double[] survival = {-1.0};
        lobe.reflectionDensity(in, out, normal, ScatteringComponent.ALL, density, survival);
        return new double[] {density[0], survival[0]};
    }

    private static double[] transmissionDensity(
        PhongLobe lobe, double inIndex, double outIndex, Vector3Dd in, Vector3Dd out, Vector3Dd normal)
    {
        double[] density = {-1.0};
        double[] survival = {-1.0};
        lobe.transmissionDensity(inIndex, outIndex, in, out, normal, ScatteringComponent.ALL, density, survival);
        return new double[] {density[0], survival[0]};
    }

    @Test
    void given_aLobe_when_copyingIt_then_itsAttributesAreKept()
    {
        // 1. Arrange
        PhongLobe lobe = new PhongLobe(new ColorRgb(0.5, 0.25, 0.125), new ColorRgb(0.1, 0.2, 0.3), 12.0);

        // Action
        PhongLobe copy = new PhongLobe(lobe);

        // Assert
        assertThat(copy.getDiffuse()).isEqualTo(new ColorRgb(0.5, 0.25, 0.125));
        assertThat(copy.getNonDiffuse()).isEqualTo(new ColorRgb(0.1, 0.2, 0.3));
        assertThat(copy.getExponent()).isEqualTo(12.0);
        assertThat(copy.integrated(ScatteringComponent.ALL)).isEqualTo(lobe.integrated(ScatteringComponent.ALL));
    }

    // The evaluation is the largest along the refracted direction: Ks (Ns + 2) / (2 pi)
    @Test
    void given_aGlossyTransmission_when_evaluatingIt_then_itsPeakIsTheRefractedDirection()
    {
        // 1. Arrange
        double exponent = 20.0;
        PhongLobe lobe = new PhongLobe(BLACK, new ColorRgb(0.5, 0.5, 0.5), exponent);
        Vector3Dd in = unit(0.6, 0.0, 0.8);
        double sinRefracted = 0.6 / GLASS;
        Vector3Dd refracted = unit(-sinRefracted, 0.0, -Math.sqrt(1 - sinRefracted * sinRefracted));

        // Action
        ColorRgb peak = lobe.transmissionEvaluate(AIR, GLASS, in, refracted, UP, ScatteringComponent.ALL);
        ColorRgb behind = lobe.transmissionEvaluate(AIR, GLASS, in, in, UP, ScatteringComponent.ALL);
        ColorRgb notRequested = lobe.transmissionEvaluate(AIR, GLASS, in, refracted, UP, ScatteringComponent.DIFFUSE);

        // Assert
        expectNear(0.5 * (exponent + 2.0) / (2.0 * Math.PI), peak.getR(), 1e-9);
        assertThat(behind).isEqualTo(BLACK);
        assertThat(notRequested).isEqualTo(BLACK);
    }

    @Test
    void given_aGlossyTransmission_when_samplingIt_then_theDensityIsThatOfTheDirection()
    {
        // 1. Arrange
        double power = 0.4;
        PhongLobe lobe = new PhongLobe(BLACK, new ColorRgb(power, power, power), 30.0);
        Vector3Dd in = unit(0.4, -0.3, 0.8);

        for ( int i = 0; i < 256; i++ ) {
            double x1 = (i + 0.5) / 256.0;
            double x2 = radicalInverse(i);
            double[] sampled = {0.0};
            double[] withRoulette = {0.0};

            // Action
            Vector3Dd out = lobe.transmissionSample(
                AIR, GLASS, in, UP, false, ScatteringComponent.ALL, x1, x2, sampled);
            Vector3Dd survivor = lobe.transmissionSample(
                AIR, GLASS, in, UP, true, ScatteringComponent.ALL, power * x1, x2, withRoulette);
            double[] expected = transmissionDensity(lobe, AIR, GLASS, in, out, UP);

            // Assert
            expectNear(expected[0], sampled[0], 1e-9 * (1 + expected[0]));
            expectNear(power, expected[1], 1e-12);
            expectNear(0.0, Vector3Dd.distance(out, survivor), 1e-6);
            expectNear(power * sampled[0], withRoulette[0], 1e-6 * (1 + sampled[0]));
        }
    }

    // The diffuse part is chosen by the variates under its share of the power
    @Test
    void given_aMixedTransmission_when_samplingIt_then_bothPartsAddToTheDensity()
    {
        // 1. Arrange
        PhongLobe lobe = new PhongLobe(new ColorRgb(0.3, 0.3, 0.3), new ColorRgb(0.1, 0.1, 0.1), 4.0);
        double[] density = {0.0};

        // Action
        Vector3Dd out = lobe.transmissionSample(
            AIR, AIR, UP, UP, false, ScatteringComponent.ALL, 0.3, 0.6, density);

        // Assert
        // Without a change of medium the refracted direction is that of the light
        double cosine = -ScatteringArithmetic.dot(out, UP);
        double diffuse = cosine / Math.PI;
        double glossy = 5.0 * Math.pow(cosine, 4.0) / (2.0 * Math.PI);
        expectGt(cosine, 0.0);
        expectNear(0.75 * diffuse + 0.25 * glossy, density[0], 1e-9);
    }

    @Test
    void given_nothingToScatter_when_samplingOrMeasuring_then_theDensityIsZero()
    {
        // 1. Arrange
        PhongLobe black = new PhongLobe(BLACK, BLACK, 0.0);
        PhongLobe gray = new PhongLobe(new ColorRgb(0.3, 0.3, 0.3), BLACK, 0.0);
        Vector3Dd down = new Vector3Dd(0, 0, -1);
        double[] nothing = {1.0};
        double[] absorbed = {1.0};

        // Action
        black.transmissionSample(AIR, GLASS, UP, UP, false, ScatteringComponent.ALL, 0.1, 0.5, nothing);
        gray.transmissionSample(AIR, GLASS, UP, UP, true, ScatteringComponent.ALL, 0.5, 0.5, absorbed);

        // Assert
        assertThat(nothing[0]).isZero();
        assertThat(absorbed[0]).isZero();
        assertThat(reflectionDensity(black, UP, UP, UP)).containsOnly(0.0);
        assertThat(reflectionDensity(gray, UP, down, UP)).containsOnly(0.0);
        assertThat(transmissionDensity(black, AIR, GLASS, UP, down, UP)).containsOnly(0.0);
        // It did not cross the surface
        assertThat(transmissionDensity(gray, AIR, GLASS, UP, UP, UP)).containsOnly(0.0);
    }

    // With the light on the other side of the normal, the densities are those
    // of the opposite normal, and the media are swapped
    @Test
    void given_aLightBelowTheSurface_when_measuringTheDensity_then_theNormalIsTurned()
    {
        // 1. Arrange
        PhongLobe lobe = new PhongLobe(new ColorRgb(0.3, 0.3, 0.3), new ColorRgb(0.2, 0.2, 0.2), 6.0);
        Vector3Dd down = new Vector3Dd(0, 0, -1);
        Vector3Dd in = unit(0.2, 0.1, -0.9);
        Vector3Dd reflected = unit(-0.3, 0.1, -0.8);
        Vector3Dd transmitted = unit(-0.1, -0.1, 0.9);

        // Action
        double[] reflection = reflectionDensity(lobe, in, reflected, UP);
        double[] transmission = transmissionDensity(lobe, AIR, GLASS, in, transmitted, UP);

        // Assert
        expectGt(reflection[0], 0.0);
        assertThat(reflection).containsExactly(reflectionDensity(lobe, in, reflected, down));
        assertThat(transmission).containsExactly(transmissionDensity(lobe, GLASS, AIR, in, transmitted, down));
    }

    @Test
    void given_aGrazingLight_when_theGlossySampleIsBelowTheSurface_then_itsDensityIsZero()
    {
        // 1. Arrange
        PhongLobe lobe = new PhongLobe(BLACK, new ColorRgb(0.5, 0.5, 0.5), 1.0);
        Vector3Dd in = unit(1.0, 0.0, 0.01);
        int below = 0;

        for ( int i = 0; i < 64; i++ ) {
            double[] density = {-1.0};

            // Action
            Vector3Dd out = lobe.reflectionSample(
                in, UP, false, ScatteringComponent.ALL, (i + 0.5) / 64.0, radicalInverse(i), density);

            // Assert
            if ( ScatteringArithmetic.dot(out, UP) <= 0 ) {
                below++;
                assertThat(density[0]).isZero();
            }
            else {
                assertThat(density[0]).isPositive();
            }
        }

        // Assert
        assertThat(below).isBetween(10, 54);
    }
}
