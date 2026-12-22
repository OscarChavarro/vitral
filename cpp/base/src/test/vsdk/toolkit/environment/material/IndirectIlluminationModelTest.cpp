#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/material/IndirectIlluminationModel.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"

TEST(IndirectIlluminationModelTest, given_names_when_converting_then_roundTrip) {
    // 1. Arrange
    IndirectIlluminationModel model = IndirectIlluminationModel::CONSTANT_AMBIENT;

    // Action
    bool known = IndirectIlluminationModelUtil::fromName("constantAmbient", model);
    bool unknown = IndirectIlluminationModelUtil::fromName("radiosity", model);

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
    bool byDefault = configuration.isIndirectIlluminationModelSet(IndirectIlluminationModel::CONSTANT_AMBIENT);
    configuration.setIndirectIlluminationModels(IndirectIlluminationModelUtil::NONE);
    RendererConfiguration copy = configuration.clone();

    // Assert
    EXPECT_TRUE(byDefault);
    EXPECT_EQ(IndirectIlluminationModelUtil::NONE, copy.getIndirectIlluminationModels());
    EXPECT_FALSE(copy.isIndirectIlluminationModelSet(IndirectIlluminationModel::CONSTANT_AMBIENT));
    EXPECT_EQ(0, copy.compareTo(configuration));
    EXPECT_NE(0, copy.compareTo(other));
    EXPECT_TRUE(copy.toString().endsWith("  - Indirect illumination: none\n"));
    EXPECT_TRUE(other.toString().endsWith("  - Indirect illumination: constantAmbient\n"));
}
