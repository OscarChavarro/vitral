#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

TEST(ScatteringComponentTest, SplitsReflectionAndTransmissionBits) {
    // 1. Arrange
    const int both = ScatteringComponent::REFLECTION_GLOSSY | ScatteringComponent::TRANSMISSION_DIFFUSE;

    // Action
    const int reflected = ScatteringComponent::reflectionComponents(both);
    const int transmitted = ScatteringComponent::transmissionComponents(both);

    // Assert
    EXPECT_EQ(ScatteringComponent::GLOSSY, reflected);
    EXPECT_EQ(ScatteringComponent::DIFFUSE, transmitted);
}

TEST(ScatteringComponentTest, ScatteringMasksCoverBothLobes) {
    // 1. Arrange
    const int diffuse = ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::TRANSMISSION_DIFFUSE;
    const int glossy = ScatteringComponent::REFLECTION_GLOSSY | ScatteringComponent::TRANSMISSION_GLOSSY;
    const int specular = ScatteringComponent::REFLECTION_SPECULAR | ScatteringComponent::TRANSMISSION_SPECULAR;

    // Action
    const int all = ScatteringComponent::SCATTERING_ALL;

    // Assert
    EXPECT_EQ(diffuse, ScatteringComponent::SCATTERING_DIFFUSE);
    EXPECT_EQ(glossy, ScatteringComponent::SCATTERING_GLOSSY);
    EXPECT_EQ(specular, ScatteringComponent::SCATTERING_SPECULAR);
    EXPECT_EQ((1 << ScatteringComponent::SCATTERING_COMPONENTS) - 1, all);
    EXPECT_EQ(ScatteringComponent::ALL, ScatteringComponent::reflectionComponents(all));
    EXPECT_EQ(ScatteringComponent::ALL, ScatteringComponent::transmissionComponents(all));
}

VITRAL_TEST_MAIN()
