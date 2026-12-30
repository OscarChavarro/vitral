#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/light/AmbientLight.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/illumination/ConstantAmbientProvider.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.h"

TEST(ConstantAmbientProviderTest, given_ambientAndPointLights_when_evaluating_then_sumsOnlyTheAmbientEmissions) {
    // 1. Arrange
    AmbientLight ambient1(ColorRgb(0.1, 0.2, 0.3));
    PointLight point(Vector3Dd(1, 2, 3), ColorRgb(5, 5, 5));
    AmbientLight ambient2(ColorRgb(0.25, 0.5, 0.75));
    ArrayList<Light*> lights;
    lights.add(&ambient1);
    lights.add(&point);
    lights.add(&ambient2);
    RayHit hit;
    SimpleMaterial material;
    ConstantAmbientProvider provider;

    // Action
    ColorRgb irradiance = provider.evaluateIrradiance(
        IndirectIlluminationQuery(lights, &hit, Vector3Dd(0, 0, 1), &material));

    // Assert
    EXPECT_DOUBLE_EQ(0.35, irradiance.r());
    EXPECT_DOUBLE_EQ(0.7, irradiance.g());
    EXPECT_DOUBLE_EQ(1.05, irradiance.b());
    EXPECT_EQ(IndirectIlluminationReflectance::AMBIENT_COEFFICIENT, provider.getReflectance());
    EXPECT_FALSE(provider.includesDirectDiffuse());
    EXPECT_STREQ("constantAmbient", provider.getName());
}

TEST(ConstantAmbientProviderTest, given_noAmbientLights_when_evaluating_then_irradianceIsBlack) {
    // 1. Arrange
    PointLight point(Vector3Dd(1, 2, 3), ColorRgb(1, 1, 1));
    ArrayList<Light*> lights;
    lights.add(&point);
    lights.add((Light*)0);
    RayHit hit;
    ConstantAmbientProvider provider;

    // Action
    ColorRgb irradiance = provider.evaluateIrradiance(
        IndirectIlluminationQuery(lights, &hit, Vector3Dd(0, 0, 1), (const SimpleMaterial*)0));

    // Assert
    EXPECT_EQ(0.0, irradiance.r());
    EXPECT_EQ(0.0, irradiance.g());
    EXPECT_EQ(0.0, irradiance.b());
}

VITRAL_TEST_MAIN()
