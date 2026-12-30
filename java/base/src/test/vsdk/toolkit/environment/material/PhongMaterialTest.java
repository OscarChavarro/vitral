package vsdk.toolkit.environment.material;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatExceptionOfType;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.environment.material.PhongTestSupport.UP;
import static vsdk.toolkit.environment.material.PhongTestSupport.expectColor;
import static vsdk.toolkit.environment.material.PhongTestSupport.pointWithNormal;
import static vsdk.toolkit.environment.material.PhongTestSupport.radicalInverse;
import static vsdk.toolkit.environment.material.PhongTestSupport.unit;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/material/PhongMaterialTest.cpp`;
the test methods whose name is that of a cpp test are its port.
*/
class PhongMaterialTest
{
    @Test
    void ScatteredPowerAddsReflectionAndTransmissionByComponent()
    {
        // 1. Arrange
        final PhongMaterial material = new PhongMaterial(
            "glass",
            new PhongLobe(new ColorRgb(0.5, 0.5, 0.5), new ColorRgb(0.25, 0.25, 0.25), 10.0),
            new PhongLobe(new ColorRgb(0.125, 0.0, 0.0), new ColorRgb(0.0, 0.0, 0.0625), 300.0),
            null,
            null,
            true);

        // Action
        final ColorRgb firstPower =
            material.scatteredPower(ScatteringComponent.REFLECTION_DIFFUSE, null);
        final ColorRgb secondPower =
            material.scatteredPower(ScatteringComponent.REFLECTION_DIFFUSE | ScatteringComponent.TRANSMISSION_DIFFUSE, null);
        final ColorRgb thirdPower =
            material.scatteredPower(ScatteringComponent.TRANSMISSION_SPECULAR, null);
        final ColorRgb emittance = material.emittance(ScatteringComponent.ALL);

        // Assert
        expectColor(0.5, 0.5, 0.5, firstPower);
        expectColor(0.5 + 0.125, 0.5, 0.5, secondPower);
        expectColor(0.0, 0.0, 0.0625, thirdPower);
        expectColor(0.0, 0.0, 0.0, emittance);
        expectFalse(material.hasEmission());
        expectTrue(material.isSided());
        expectEq("glass", material.getName());
    }

    @Test
    void TextureReplacesTheDiffuseReflection()
    {
        // 1. Arrange
        final byte[] texel = {(byte)255, (byte)0, (byte)51};
        final Texture texture = new Texture(1, 1, 3, texel);
        final PhongMaterial material = new PhongMaterial(
            "painted",
            new PhongLobe(new ColorRgb(0.5, 0.5, 0.5), new ColorRgb(0.25, 0.25, 0.25), 10.0),
            null,
            null,
            texture,
            false);
        final Vector3Dd coordinate = new Vector3Dd(0.5, 0.5, 0.0);

        // Action
        final ColorRgb textured = material.scatteredPower(ScatteringComponent.REFLECTION_DIFFUSE, coordinate);
        final ColorRgb expected = texture.evaluateColor(0.5, 0.5);
        final ColorRgb withGlossy = material.scatteredPower(
            ScatteringComponent.REFLECTION_DIFFUSE | ScatteringComponent.REFLECTION_GLOSSY, coordinate);
        final ColorRgb power = material.scatteredPower(ScatteringComponent.REFLECTION_DIFFUSE, null);

        // Assert
        expectColor(expected.getR(), expected.getG(), expected.getB(), textured);
        expectColor(expected.getR() + 0.25, expected.getG() + 0.25, expected.getB() + 0.25, withGlossy);
        expectColor(0.0, 0.0, 0.0, power);
    }

    @Test
    void EmittanceAndDeepCopy()
    {
        // 1. Arrange
        final PhongMaterial light = new PhongMaterial(
            "lamp",
            null,
            null,
            new PhongLobe(new ColorRgb(10.0, 9.0, 8.0), new ColorRgb(0.0, 0.0, 0.0), 0.0),
            null,
            false);

        // Action
        final ColorRgb lightEmittance = light.emittance(ScatteringComponent.DIFFUSE);
        final ColorRgb power = light.scatteredPower(ScatteringComponent.REFLECTION_DIFFUSE, null);

        final Material copy = light.copy();
        final PhongMaterial phongCopy = (PhongMaterial)copy;
        final ColorRgb phongCopyEmittance = phongCopy.emittance(ScatteringComponent.DIFFUSE);

        // Assert
        expectColor(10.0, 9.0, 8.0, lightEmittance);
        expectColor(0.0, 0.0, 0.0, power);
        expectTrue(light.getEmission() != phongCopy.getEmission());
        expectColor(10.0, 9.0, 8.0, phongCopyEmittance);
        expectEq("lamp", phongCopy.getName());

        // Action
        final Material translated = copy.translate(null);

        // Assert
        expectTrue(copy == translated);
    }

    @Test
    void SampledScatteringDensityMatchesScatteringDensity()
    {
        // 1. Arrange
        final PhongMaterial glass = new PhongMaterial(
            "glass",
            new PhongLobe(new ColorRgb(0.3, 0.3, 0.3), new ColorRgb(0.2, 0.2, 0.2), 30.0),
            new PhongLobe(new ColorRgb(0.0, 0.0, 0.0), new ColorRgb(0.4, 0.4, 0.4), 30.0),
            null, null, false, 1.5, 0.0);
        final PhongMaterial air = new PhongMaterial("air", null, null, null, null, false);
        final SurfaceShadingPoint point = pointWithNormal(UP);
        final Vector3Dd in = unit(0.3, 0.2, 0.9);
        final int all = ScatteringComponent.REFLECTION_DIFFUSE | ScatteringComponent.REFLECTION_GLOSSY
            | ScatteringComponent.TRANSMISSION_GLOSSY;
        int produced = 0;
        // Precondition: the glass refracts with respect to the air
        expectEq(1.5, glass.getRefractionIndex());
        expectEq(1.0, air.getRefractionIndex());

        for ( int i = 0; i < 512; i++ ) {
            double[] sampled = {0.0};
            double[] density = {0.0};
            double[] survival = {0.0};

            // Action
            final Vector3Dd out = glass.scatteringSample(
                point, air, glass, in, false, all, (i + 0.5) / 512.0, radicalInverse(i), sampled);
            if ( sampled[0] == 0.0 ) {
                continue;
            }
            produced++;
            glass.scatteringDensity(point, air, glass, in, out, all, density, survival);

            // Assert
            expectNear(sampled[0], density[0], 1e-4 * (1.0 + density[0]));
            expectNear((0.3 + 0.2 + 0.4), survival[0], 1e-6);
        }

        // Assert
        expectGt(produced, 300);
    }

    @Test
    void GeometricRefractionIndexKeepsTheNormalIncidenceReflectance()
    {
        // 1. Arrange
        final PhongMaterial metal = new PhongMaterial(
            "metal", null,
            new PhongLobe(new ColorRgb(0.0, 0.0, 0.0), new ColorRgb(0.4, 0.4, 0.4), 30.0),
            null, null, false, 2.0, 1.0);
        final PhongMaterial glass = new PhongMaterial(
            "glass", null,
            new PhongLobe(new ColorRgb(0.0, 0.0, 0.0), new ColorRgb(0.4, 0.4, 0.4), 30.0),
            null, null, false, 1.5, 0.0);
        final PhongMaterial opaque = new PhongMaterial("opaque", null, null, null, null, false, 2.0, 1.0);

        // Action
        final double metalIndex = metal.getGeometricRefractionIndex();
        final double glassIndex = glass.getGeometricRefractionIndex();
        final double opaqueIndex = opaque.getGeometricRefractionIndex();

        // Assert: |n - 1|^2 / |n + 1|^2 = 2 / 10 for n = 2 + i
        final double root = Math.sqrt(0.2);
        expectDoubleEq((1.0 + root) / (1.0 - root), metalIndex);
        final double reflectance = (metalIndex - 1.0) * (metalIndex - 1.0) / ((metalIndex + 1.0) * (metalIndex + 1.0));
        expectNear(0.2, reflectance, 1e-12);
        expectNear(1.5, glassIndex, 1e-12);
        expectDoubleEq(1.0, opaqueIndex);
    }

    @Test
    void ComponentsSumToTheWholeEvaluation()
    {
        // 1. Arrange
        final PhongMaterial material = new PhongMaterial(
            "plastic",
            new PhongLobe(new ColorRgb(0.5, 0.4, 0.3), new ColorRgb(0.2, 0.2, 0.2), 8.0),
            null, null, null, false);
        final SurfaceShadingPoint point = pointWithNormal(UP);
        final Vector3Dd in = unit(0.2, 0.0, 1.0);
        final Vector3Dd out = unit(0.25, 0.05, 1.0);
        ColorRgb[] parts = new ColorRgb[6];

        // Action
        final ColorRgb sum = material.scatteringEvaluateComponents(
            point, null, null, in, out, ScatteringComponent.REFLECTION_DIFFUSE | ScatteringComponent.REFLECTION_GLOSSY, parts);
        final ColorRgb whole = material.scatteringEvaluate(
            point, null, null, in, out, ScatteringComponent.REFLECTION_DIFFUSE | ScatteringComponent.REFLECTION_GLOSSY);

        // Assert
        expectNear(whole.getR(), sum.getR(), 1e-12);
        expectNear(0.5 / Math.PI, parts[0].getR(), 1e-12);
        expectEq(0.0, parts[2].getR());
    }

    @Test
    void DiffuseEmission()
    {
        // 1. Arrange
        final PhongMaterial lamp = new PhongMaterial(
            "lamp", null, null,
            new PhongLobe(new ColorRgb(10.0, 10.0, 10.0), new ColorRgb(0.0, 0.0, 0.0), 0.0),
            null, false);
        final SurfaceShadingPoint point = pointWithNormal(UP);
        double[] density = {0.0};

        // Action
        final ColorRgb radiance = lamp.emissionEvaluate(point, unit(0.0, 0.6, 0.8), ScatteringComponent.DIFFUSE, density);

        // Assert
        expectNear(10.0 / Math.PI, radiance.getR(), 1e-5);
        expectNear(0.8 / Math.PI, density[0], 1e-6);

        // Action
        final ColorRgb emissionBelow =
            lamp.emissionEvaluate(point, unit(0.0, 0.6, -0.8), ScatteringComponent.DIFFUSE, density);
        ColorRgb[] sampledRadiance = {new ColorRgb()};
        final Vector3Dd out = lamp.emissionSample(point, ScatteringComponent.DIFFUSE, 0.25, 0.5, sampledRadiance, density);

        // Assert
        expectEq(0.0, emissionBelow.getR());
        expectNear(ScatteringArithmetic.dot(out, UP) / Math.PI, density[0], 1e-6);
        expectNear(radiance.getR(), sampledRadiance[0].getR(), 1e-12);
    }

    private static final ColorRgb BLACK = new ColorRgb(0, 0, 0);
    private static final int EVERY_COMPONENT = 63;

    private static ColorRgb gray(double level)
    {
        return new ColorRgb(level, level, level);
    }

    private static PhongLobe diffuseLobe(double level)
    {
        return new PhongLobe(gray(level), BLACK, 0.0);
    }

    private static PhongLobe glossyLobe(double level)
    {
        return new PhongLobe(BLACK, gray(level), 10.0);
    }

    private static PhongMaterial createPainted(PhongLobe reflection, PhongLobe transmission)
    {
        Texture texture = new Texture(1, 1, 3, new byte[] {102, 102, 102});
        return new PhongMaterial("painted", reflection, transmission, null, texture, false, 1.5, 0.25);
    }

    private static SurfaceShadingPoint createTexturedPoint()
    {
        return new SurfaceShadingPoint(UP, true, new Vector3Dd(0.5, 0.5, 0), true);
    }

    @Test
    void given_aMaterial_when_readingIt_then_itHasWhatItWasBuiltWith()
    {
        // 1. Arrange
        PhongLobe reflection = diffuseLobe(0.1);
        PhongLobe transmission = diffuseLobe(0.2);

        // Action
        PhongMaterial glass = createPainted(reflection, transmission);
        PhongMaterial opaque = createPainted(reflection, null);
        PhongMaterial unnamed = new PhongMaterial(null, null, null, null, null, true);

        // Assert
        assertThat(glass.getReflection()).isSameAs(reflection);
        assertThat(glass.getTransmission()).isSameAs(transmission);
        assertThat(glass.isTextured()).isTrue();
        assertThat(glass.getTexture()).isNotNull();
        assertThat(glass.getRefractionIndex()).isEqualTo(1.5);
        assertThat(glass.getRefractionIndexImaginary()).isEqualTo(0.25);
        // Without transmission it is the vacuum, but the index is kept
        assertThat(opaque.getRefractionIndex()).isEqualTo(1.0);
        assertThat(opaque.getRefractionIndexImaginary()).isZero();
        assertThat(opaque.getStoredRefractionIndexReal()).isEqualTo(1.5);
        assertThat(opaque.getStoredRefractionIndexImaginary()).isEqualTo(0.25);
        assertThat(unnamed.getName()).isEmpty();
        assertThat(unnamed.isTextured()).isFalse();
    }

    @Test
    void given_aMaterial_when_copyingOrTransformingIt_then_theTextureIsShared()
    {
        // 1. Arrange
        PhongMaterial material = createPainted(diffuseLobe(0.1), diffuseLobe(0.2));
        Vector3Dd vector = new Vector3Dd(1, 2, 3);

        // Action
        PhongMaterial copy = (PhongMaterial)material.copy();

        // Assert
        assertThat(copy.getTexture()).isSameAs(material.getTexture());
        assertThat(copy.getTransmission()).isNotSameAs(material.getTransmission());
        assertThat(copy.getRefractionIndex()).isEqualTo(1.5);
        assertThat(material.rotate(vector)).isSameAs(material);
        assertThat(material.scale(vector)).isSameAs(material);
    }

    @Test
    void given_lobesThatAreNotFinite_when_askingForThePower_then_itIsReported()
    {
        // 1. Arrange
        PhongLobe infinite = diffuseLobe(Double.POSITIVE_INFINITY);
        PhongMaterial reflector = new PhongMaterial("broken", infinite, null, null, null, false);
        PhongMaterial transmitter = new PhongMaterial("broken", null, infinite, null, null, false);

        // Action / Assert
        assertThatExceptionOfType(VSDKFatalException.class)
            .isThrownBy(() -> reflector.scatteredPower(EVERY_COMPONENT, null));
        assertThatExceptionOfType(VSDKFatalException.class)
            .isThrownBy(() -> transmitter.scatteredPower(EVERY_COMPONENT, null));
    }

    @Test
    void given_aTexturedMaterial_when_evaluatingIt_then_theTextureScattersAsADiffuseReflector()
    {
        // 1. Arrange
        PhongMaterial material = createPainted(diffuseLobe(0.7), null);
        Vector3Dd out = unit(0.1, 0.2, 0.9);
        double albedo = material.getTexture().evaluateColor(0.5, 0.5).getR();

        // Action
        ColorRgb textured = material.scatteringEvaluate(
            createTexturedPoint(), null, null, UP, out, ScatteringComponent.REFLECTION_DIFFUSE);
        ColorRgb withoutCoordinate = material.scatteringEvaluate(
            pointWithNormal(UP), null, null, UP, out, ScatteringComponent.REFLECTION_DIFFUSE);

        // Assert
        expectNear(albedo / Math.PI, textured.getR(), 1e-12);
        assertThat(withoutCoordinate).isEqualTo(BLACK);
    }

    // The media of null have the index 0 on evaluation, so both are the same one
    @Test
    void given_aGlassInTheSameMedium_when_evaluatingIt_then_theTransmissionIsAdded()
    {
        // 1. Arrange
        PhongMaterial glass = new PhongMaterial(
            "glass", diffuseLobe(0.1), diffuseLobe(0.4), null, null, false, 1.5, 0.0);
        PhongMaterial withoutReflection = new PhongMaterial("glass", null, diffuseLobe(0.4), null, null, false);
        Vector3Dd down = new Vector3Dd(0, 0, -1);

        // Action
        ColorRgb through = glass.scatteringEvaluate(pointWithNormal(UP), glass, glass, UP, down, EVERY_COMPONENT);
        ColorRgb back = glass.scatteringEvaluate(pointWithNormal(UP), glass, glass, UP, UP, EVERY_COMPONENT);
        ColorRgb ignored =
            withoutReflection.scatteringEvaluate(pointWithNormal(UP), glass, glass, UP, down, EVERY_COMPONENT);

        // Assert
        expectNear(0.4 / Math.PI, through.getR(), 1e-12);
        expectNear(0.1 / Math.PI, back.getR(), 1e-12);
        assertThat(ignored).isEqualTo(BLACK);
    }

    @Test
    void given_aTexturedGlossyMaterial_when_samplingIt_then_theDensityIsThatOfTheDirection()
    {
        // 1. Arrange
        PhongMaterial material = createPainted(glossyLobe(0.25), null);
        SurfaceShadingPoint point = createTexturedPoint();
        Vector3Dd in = unit(0.1, 0.2, 0.9);
        double scattering = material.getTexture().evaluateColor(0.5, 0.5).getR() + 0.25;
        int produced = 0;

        for ( int i = 0; i < 256; i++ ) {
            double x1 = (i + 0.5) / 256.0;
            double x2 = radicalInverse(i);
            double[] sampled = {0.0};
            double[] withRoulette = {0.0};
            double[] density = {0.0};
            double[] survival = {0.0};

            // Action
            Vector3Dd out = material.scatteringSample(
                point, null, null, in, false, EVERY_COMPONENT, x1, x2, sampled);
            material.scatteringSample(
                point, null, null, in, true, EVERY_COMPONENT, scattering * x1, x2, withRoulette);
            if ( sampled[0] == 0.0 ) {
                continue;
            }
            produced++;
            material.scatteringDensity(point, null, null, in, out, EVERY_COMPONENT, density, survival);

            // Assert
            expectNear(density[0], sampled[0], 1e-9 * (1 + density[0]));
            expectNear(scattering, survival[0], 1e-12);
            expectNear(scattering * sampled[0], withRoulette[0], 1e-6 * (1 + sampled[0]));
        }

        // Assert
        expectGt(produced, 200);
    }

    @Test
    void given_aTransmissionAlone_when_samplingIt_then_theDirectionCrossesTheSurface()
    {
        // 1. Arrange
        PhongMaterial material = new PhongMaterial("film", null, glossyLobe(0.5), null, null, false, 1.5, 0.0);
        double[] sampled = {0.0};
        double[] density = {0.0};
        double[] survival = {0.0};

        // Action
        Vector3Dd out = material.scatteringSample(
            pointWithNormal(UP), material, material, UP, false, EVERY_COMPONENT, 0.4, 0.3, sampled);
        material.scatteringDensity(
            pointWithNormal(UP), material, material, UP, out, EVERY_COMPONENT, density, survival);

        // Assert
        expectGt(0.0, ScatteringArithmetic.dot(out, UP));
        expectGt(sampled[0], 0.0);
        expectNear(sampled[0], density[0], 1e-9);
        expectNear(0.5, survival[0], 1e-12);
    }

    @Test
    void given_nothingToScatter_when_samplingOrMeasuring_then_theDensityIsZero()
    {
        // 1. Arrange
        PhongMaterial black = new PhongMaterial("black", null, null, null, null, false);
        PhongMaterial gray = new PhongMaterial("gray", diffuseLobe(0.3), null, null, null, false);
        double[] nothing = {1.0};
        double[] absorbed = {1.0};
        double[] density = {1.0};
        double[] survival = {1.0};

        // Action
        black.scatteringSample(pointWithNormal(UP), null, null, UP, false, EVERY_COMPONENT, 0.1, 0.5, nothing);
        gray.scatteringSample(pointWithNormal(UP), null, null, UP, true, EVERY_COMPONENT, 0.5, 0.5, absorbed);
        black.scatteringDensity(pointWithNormal(UP), null, null, UP, UP, EVERY_COMPONENT, density, survival);

        // Assert
        assertThat(nothing[0]).isZero();
        assertThat(absorbed[0]).isZero();
        assertThat(density[0]).isZero();
        assertThat(survival[0]).isZero();
    }

    @Test
    void given_aGrazingLight_when_theSampleIsBelowTheSurface_then_itsDensityIsZero()
    {
        // 1. Arrange
        PhongMaterial material = new PhongMaterial(
            "grazed", new PhongLobe(BLACK, gray(0.5), 1.0), null, null, null, false);
        Vector3Dd in = unit(1.0, 0.0, 0.01);
        int below = 0;

        for ( int i = 0; i < 64; i++ ) {
            double[] density = {-1.0};

            // Action
            Vector3Dd out = material.scatteringSample(
                pointWithNormal(UP), null, null, in, false, EVERY_COMPONENT, (i + 0.5) / 64.0, radicalInverse(i),
                density);

            // Assert
            if ( ScatteringArithmetic.dot(out, UP) <= 0 ) {
                below++;
                assertThat(density[0]).isZero();
            }
        }

        // Assert
        assertThat(below).isPositive();
    }

    @Test
    void given_aPointWithoutNormal_when_shadingIt_then_nothingIsScatteredNorEmitted()
    {
        // 1. Arrange
        PhongMaterial material = new PhongMaterial("lamp", diffuseLobe(0.5), null, diffuseLobe(3.0), null, false);
        SurfaceShadingPoint point = new SurfaceShadingPoint(UP, false, new Vector3Dd(), false);
        double[] sampled = {1.0};
        double[] density = {1.0};
        double[] survival = {1.0};
        double[] emitted = {1.0};
        double[] emissionSampled = {1.0};
        ColorRgb[] radiance = {gray(1)};

        // Action
        ColorRgb scattered = material.scatteringEvaluate(point, null, null, UP, UP, EVERY_COMPONENT);
        material.scatteringSample(point, null, null, UP, false, EVERY_COMPONENT, 0.1, 0.5, sampled);
        material.scatteringDensity(point, null, null, UP, UP, EVERY_COMPONENT, density, survival);
        ColorRgb emission = material.emissionEvaluate(point, UP, ScatteringComponent.ALL, emitted);
        ColorRgb withoutPoint = material.emissionEvaluate(null, UP, ScatteringComponent.ALL, null);
        Vector3Dd direction =
            material.emissionSample(point, ScatteringComponent.ALL, 0.1, 0.5, radiance, emissionSampled);
        Vector3Dd withoutPointDirection =
            material.emissionSample(null, ScatteringComponent.ALL, 0.1, 0.5, null, null);

        // Assert
        assertThat(scattered).isEqualTo(BLACK);
        assertThat(emission).isEqualTo(BLACK);
        assertThat(withoutPoint).isEqualTo(BLACK);
        assertThat(radiance[0]).isEqualTo(BLACK);
        assertThat(new double[] {sampled[0], density[0], survival[0], emitted[0], emissionSampled[0]})
            .containsOnly(0.0);
        assertThat(direction).isEqualTo(UP);
        assertThat(withoutPointDirection).isEqualTo(UP);
    }

    @Test
    void given_onlyADiffuseEmission_when_askingForOtherComponents_then_nothingIsEmitted()
    {
        // 1. Arrange
        PhongMaterial lamp = new PhongMaterial("lamp", null, null, diffuseLobe(3.0), null, false);
        PhongMaterial dark = new PhongMaterial("dark", null, null, null, null, false);
        double[] density = {1.0};
        double[] sampled = {1.0};
        ColorRgb[] radiance = {gray(1)};
        ColorRgb[] darkRadiance = {gray(1)};

        // Action
        ColorRgb glossy = lamp.emissionEvaluate(pointWithNormal(UP), UP, ScatteringComponent.GLOSSY, density);
        lamp.emissionSample(pointWithNormal(UP), ScatteringComponent.GLOSSY, 0.1, 0.5, radiance, sampled);
        ColorRgb darkEmission = dark.emissionEvaluate(pointWithNormal(UP), UP, ScatteringComponent.ALL, null);
        dark.emissionSample(pointWithNormal(UP), ScatteringComponent.ALL, 0.1, 0.5, darkRadiance, null);

        // Assert
        assertThat(glossy).isEqualTo(BLACK);
        assertThat(density[0]).isZero();
        assertThat(sampled[0]).isZero();
        assertThat(radiance[0]).isEqualTo(BLACK);
        assertThat(darkEmission).isEqualTo(BLACK);
        assertThat(darkRadiance[0]).isEqualTo(BLACK);
    }

    @Test
    void given_aLamp_when_theHoldersAreNull_then_theEmissionIsTheSame()
    {
        // 1. Arrange
        PhongMaterial lamp = new PhongMaterial("lamp", null, null, diffuseLobe(3.0), null, false);
        double[] density = {0.0};

        // Action
        ColorRgb radiance = lamp.emissionEvaluate(pointWithNormal(UP), UP, ScatteringComponent.DIFFUSE, null);
        Vector3Dd expected =
            lamp.emissionSample(pointWithNormal(UP), ScatteringComponent.DIFFUSE, 0.2, 0.4, null, density);
        Vector3Dd direction =
            lamp.emissionSample(pointWithNormal(UP), ScatteringComponent.DIFFUSE, 0.2, 0.4, null, null);

        // Assert
        expectNear(3.0 / Math.PI, radiance.getR(), 1e-12);
        assertThat(direction).isEqualTo(expected);
        assertThat(density[0]).isPositive();
    }
}
