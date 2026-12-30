#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/material/Material.h"
#include "vsdk/toolkit/environment/material/PhongLobe.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/environment/material/PhongTestSupport.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/environment/material/SurfaceShadingPoint.h"
#include "vsdk/toolkit/environment/material/Texture.h"

TEST(PhongMaterialTest, ScatteredPowerAddsReflectionAndTransmissionByComponent) {
    // 1. Arrange
    const PhongMaterial material(
        "glass",
        new PhongLobe(ColorRgb(0.5, 0.5, 0.5), ColorRgb(0.25, 0.25, 0.25), 10.0),
        new PhongLobe(ColorRgb(0.125, 0.0, 0.0), ColorRgb(0.0, 0.0, 0.0625), 300.0),
        NULL,
        NULL,
        true);

    // Action
    const ColorRgb diffuse = material.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, NULL);
    const ColorRgb allDiffuse = material.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::TRANSMISSION_DIFFUSE, NULL);
    const ColorRgb transmittedSpecular = material.scatteredPower(ScatteringComponent::TRANSMISSION_SPECULAR, NULL);
    const ColorRgb emitted = material.emittance(ScatteringComponent::ALL);

    // Assert
    expectColor(0.5, 0.5, 0.5, diffuse);
    expectColor(0.5 + 0.125, 0.5, 0.5, allDiffuse);
    expectColor(0.0, 0.0, 0.0625, transmittedSpecular);
    expectColor(0.0, 0.0, 0.0, emitted);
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
        NULL,
        NULL,
        &texture,
        false);
    const Vector3Dd coordinate(0.5, 0.5, 0.0);
    const ColorRgb expected = texture.evaluateColor(0.5, 0.5);

    // Action
    const ColorRgb textured = material.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, &coordinate);
    const ColorRgb withGlossy = material.scatteredPower(
        ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::REFLECTION_GLOSSY, &coordinate);
    const ColorRgb withoutCoordinate = material.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, NULL);

    // Assert
    expectColor(expected.getR(), expected.getG(), expected.getB(), textured);
    expectColor(expected.getR() + 0.25, expected.getG() + 0.25, expected.getB() + 0.25, withGlossy);
    expectColor(0.0, 0.0, 0.0, withoutCoordinate);
}

TEST(PhongMaterialTest, EmittanceAndDeepCopy) {
    // 1. Arrange
    const PhongMaterial light(
        "lamp",
        NULL,
        NULL,
        new PhongLobe(ColorRgb(10.0, 9.0, 8.0), ColorRgb(0.0, 0.0, 0.0), 0.0),
        NULL,
        false);

    // Action
    const ColorRgb emitted = light.emittance(ScatteringComponent::DIFFUSE);
    const ColorRgb reflected = light.scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, NULL);

    // Assert
    expectColor(10.0, 9.0, 8.0, emitted);
    expectColor(0.0, 0.0, 0.0, reflected);

    // Action
    Material *copy = light.copy();
    const PhongMaterial *phongCopy = (const PhongMaterial *)copy;
    const ColorRgb copiedEmission = phongCopy->emittance(ScatteringComponent::DIFFUSE);

    // Assert
    EXPECT_NE(light.getEmission(), phongCopy->getEmission());
    expectColor(10.0, 9.0, 8.0, copiedEmission);
    EXPECT_STREQ("lamp", phongCopy->getName());
    EXPECT_EQ(copy, copy->translate(NULL));
    delete copy;
}

TEST(PhongMaterialTest, SampledScatteringDensityMatchesScatteringDensity) {
    // 1. Arrange
    const PhongMaterial glass(
        "glass",
        new PhongLobe(ColorRgb(0.3, 0.3, 0.3), ColorRgb(0.2, 0.2, 0.2), 30.0),
        new PhongLobe(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.4, 0.4, 0.4), 30.0),
        NULL, NULL, false, 1.5, 0.0);
    const PhongMaterial air("air", NULL, NULL, NULL, NULL, false);
    const SurfaceShadingPoint point = pointWithNormal(UP);
    const Vector3Dd in = unit(0.3, 0.2, 0.9);
    const int all = ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::REFLECTION_GLOSSY
        | ScatteringComponent::TRANSMISSION_GLOSSY;
    int produced = 0;
    for ( unsigned long i = 0; i < 512; i++ ) {
        // Action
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

        // Assert
        EXPECT_NEAR(sampled, density, 1e-4 * (1.0 + density));
        EXPECT_NEAR((0.3 + 0.2 + 0.4), survival, 1e-6);
    }
    EXPECT_FLOAT_EQ(1.5, glass.getRefractionIndex());
    EXPECT_FLOAT_EQ(1.0, air.getRefractionIndex());
    EXPECT_GT(produced, 300);
}

TEST(PhongMaterialTest, GeometricRefractionIndexKeepsTheNormalIncidenceReflectance) {
    // 1. Arrange
    const PhongMaterial metal(
        "metal", NULL,
        new PhongLobe(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.4, 0.4, 0.4), 30.0),
        NULL, NULL, false, 2.0, 1.0);
    const PhongMaterial glass(
        "glass", NULL,
        new PhongLobe(ColorRgb(0.0, 0.0, 0.0), ColorRgb(0.4, 0.4, 0.4), 30.0),
        NULL, NULL, false, 1.5, 0.0);
    const PhongMaterial opaque("opaque", NULL, NULL, NULL, NULL, false, 2.0, 1.0);

    // Action
    const double metalIndex = metal.getGeometricRefractionIndex();
    const double glassIndex = glass.getGeometricRefractionIndex();
    const double opaqueIndex = opaque.getGeometricRefractionIndex();

    // Assert: |n - 1|^2 / |n + 1|^2 = 2 / 10 for n = 2 + i
    const double root = sqrt(0.2);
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
        NULL, NULL, NULL, false);
    const SurfaceShadingPoint point = pointWithNormal(UP);
    const Vector3Dd in = unit(0.2, 0.0, 1.0);
    const Vector3Dd out = unit(0.25, 0.05, 1.0);
    ColorRgb parts[6];

    // Action
    const ColorRgb sum = material.scatteringEvaluateComponents(
        point, NULL, NULL, in, out, ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::REFLECTION_GLOSSY, parts);
    const ColorRgb whole = material.scatteringEvaluate(
        point, NULL, NULL, in, out, ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::REFLECTION_GLOSSY);

    // Assert
    EXPECT_NEAR(whole.getR(), sum.getR(), 1e-12);
    EXPECT_NEAR(0.5 / M_PI, parts[0].getR(), 1e-12);
    EXPECT_EQ(0.0, parts[2].getR());
}

TEST(PhongMaterialTest, DiffuseEmission) {
    // 1. Arrange
    const PhongMaterial lamp(
        "lamp", NULL, NULL,
        new PhongLobe(ColorRgb(10.0, 10.0, 10.0), ColorRgb(0.0, 0.0, 0.0), 0.0),
        NULL, false);
    const SurfaceShadingPoint point = pointWithNormal(UP);
    double density;

    // Action
    const ColorRgb radiance = lamp.emissionEvaluate(&point, unit(0.0, 0.6, 0.8), ScatteringComponent::DIFFUSE, &density);

    // Assert
    EXPECT_NEAR(10.0 / M_PI, radiance.getR(), 1e-5);
    EXPECT_NEAR(0.8 / M_PI, density, 1e-6);

    // Action
    const double behind = lamp.emissionEvaluate(&point, unit(0.0, 0.6, -0.8), ScatteringComponent::DIFFUSE, &density).getR();

    // Assert
    EXPECT_EQ(0.0, behind);

    // Action
    ColorRgb sampledRadiance;
    const Vector3Dd out = lamp.emissionSample(&point, ScatteringComponent::DIFFUSE, 0.25, 0.5, &sampledRadiance, &density);

    // Assert
    EXPECT_NEAR(scatteringArithmetic::dot(out, UP) / M_PI, density, 1e-6);
    EXPECT_NEAR(radiance.getR(), sampledRadiance.getR(), 1e-12);
}

VITRAL_TEST_MAIN()
