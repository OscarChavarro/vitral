#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/material/IndirectIlluminationModel.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"

TEST(IndirectIlluminationModelTest, given_names_when_converting_then_roundTrip) {
    // 1. Arrange
    IndirectIlluminationModel::Value model = IndirectIlluminationModel::CONSTANT_AMBIENT;

    // Action
    BOOLEAN known = IndirectIlluminationModelUtil::fromName("constantAmbient", model);
    BOOLEAN unknown = IndirectIlluminationModelUtil::fromName("radiosity", model);

    // Assert
    EXPECT_TRUE(known);
    EXPECT_FALSE(unknown);
    EXPECT_EQ(IndirectIlluminationModel::CONSTANT_AMBIENT, model);
    EXPECT_STREQ("constantAmbient", IndirectIlluminationModelUtil::name(model));
    EXPECT_EQ(1, IndirectIlluminationModelUtil::bit(model));
}

TEST(IndirectIlluminationModelTest, given_configuration_when_changingSchemes_then_cloneAndCompareFollow) {
    // 1. Arrange
    RendererConfiguration configuration;
    RendererConfiguration other;

    // Action
    BOOLEAN byDefault = configuration.isIndirectIlluminationModelSet(IndirectIlluminationModel::CONSTANT_AMBIENT);
    configuration.setIndirectIlluminationModels(IndirectIlluminationModelUtil::NONE);
    RendererConfiguration copy = configuration.clone();

    // Assert
    EXPECT_TRUE(byDefault);
    EXPECT_EQ((int)IndirectIlluminationModelUtil::NONE, copy.getIndirectIlluminationModels());
    EXPECT_FALSE(copy.isIndirectIlluminationModelSet(IndirectIlluminationModel::CONSTANT_AMBIENT));
    EXPECT_EQ(0, copy.compareTo(configuration));
    EXPECT_NE(0, copy.compareTo(other));
    const String copyText = copy.toString();
    const String otherText = other.toString();
    EXPECT_TRUE(copyText.endsWith(String("  - Indirect illumination: none\n")));
    EXPECT_TRUE(otherText.endsWith(String("  - Indirect illumination: constantAmbient\n")));
}

VITRAL_TEST_MAIN()
