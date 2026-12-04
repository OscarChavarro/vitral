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

VITRAL_TEST_MAIN()
