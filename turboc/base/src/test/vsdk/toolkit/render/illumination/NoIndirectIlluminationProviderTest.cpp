#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/light/AmbientLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.h"
#include "vsdk/toolkit/render/illumination/NoIndirectIlluminationProvider.h"

TEST(NoIndirectIlluminationProviderTest, given_ambientLight_when_evaluating_then_irradianceIsBlack) {
    // 1. Arrange
    AmbientLight ambient(ColorRgb(1, 1, 1));
    ArrayList<Light*> lights;
    lights.add(&ambient);
    RayHit hit;
    SimpleMaterial material;
    NoIndirectIlluminationProvider provider;

    // Action
    ColorRgb irradiance = provider.evaluateIrradiance(
        IndirectIlluminationQuery(lights, &hit, Vector3Dd(0, 0, 1), &material));
    IndirectIlluminationProvider* copy = provider.copy();

    // Assert
    EXPECT_EQ(0.0, irradiance.r());
    EXPECT_EQ(0.0, irradiance.g());
    EXPECT_EQ(0.0, irradiance.b());
    EXPECT_FALSE(provider.includesDirectDiffuse());
    EXPECT_STREQ("noIndirectIllumination", copy->getName());
    delete copy;
}

VITRAL_TEST_MAIN()
