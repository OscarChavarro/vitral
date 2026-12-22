#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/environment/material/IndirectIlluminationModel.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationProvider.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationSelector.h"

TEST(IndirectIlluminationSelectorTest, given_defaultConfiguration_when_selecting_then_constantAmbientAlone) {
    // 1. Arrange
    RendererConfiguration configuration;

    // Action
    IndirectIlluminationComposition composition = IndirectIlluminationSelector::select(&configuration);
    IndirectIlluminationComposition withoutConfiguration =
        IndirectIlluminationSelector::select((const RendererConfiguration*)0);

    // Assert
    ASSERT_EQ(1, composition.size());
    EXPECT_STREQ("constantAmbient", composition.get(0)->getName());
    ASSERT_EQ(1, withoutConfiguration.size());
    EXPECT_STREQ("constantAmbient", withoutConfiguration.get(0)->getName());
}

TEST(IndirectIlluminationSelectorTest, given_noScheme_when_selecting_then_noIndirectIllumination) {
    // 1. Arrange
    RendererConfiguration configuration;
    configuration.setIndirectIlluminationModels(IndirectIlluminationModelUtil::NONE);

    // Action
    IndirectIlluminationComposition composition = IndirectIlluminationSelector::select(&configuration);

    // Assert
    ASSERT_EQ(1, composition.size());
    EXPECT_STREQ("noIndirectIllumination", composition.get(0)->getName());
}

VITRAL_TEST_MAIN()
