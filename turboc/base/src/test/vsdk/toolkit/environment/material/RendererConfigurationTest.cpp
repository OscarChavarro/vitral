#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"

TEST(RendererConfigurationTest, CyclesEveryShadingMode) {
    // 1. Arrange
    RendererConfiguration quality;
    quality.setShadingType(RendererConfiguration::SHADING_TYPE_PHONG);
    RendererConfigurationController controller(&quality);
    KeyEvent event;
    event.setKeycode(KeyEvent::KEY_F7);

    // Action
    const BOOLEAN firstProcessed = controller.processKeyPressedEvent(event);
    const int firstShading = quality.getShadingType();
    const BOOLEAN secondProcessed = controller.processKeyPressedEvent(event);
    const int secondShading = quality.getShadingType();
    const BOOLEAN thirdProcessed = controller.processKeyPressedEvent(event);
    const int thirdShading = quality.getShadingType();
    const BOOLEAN fourthProcessed = controller.processKeyPressedEvent(event);
    const int fourthShading = quality.getShadingType();
    const BOOLEAN fifthProcessed = controller.processKeyPressedEvent(event);
    const int fifthShading = quality.getShadingType();

    // Assert
    ASSERT_TRUE(firstProcessed);
    EXPECT_EQ((int)(RendererConfiguration::SHADING_TYPE_COOK_TERRANCE), firstShading);
    ASSERT_TRUE(secondProcessed);
    EXPECT_EQ((int)(RendererConfiguration::SHADING_TYPE_NOLIGHT), secondShading);
    ASSERT_TRUE(thirdProcessed);
    EXPECT_EQ((int)(RendererConfiguration::SHADING_TYPE_FLAT), thirdShading);
    ASSERT_TRUE(fourthProcessed);
    EXPECT_EQ((int)(RendererConfiguration::SHADING_TYPE_GOURAUD), fourthShading);
    ASSERT_TRUE(fifthProcessed);
    EXPECT_EQ((int)(RendererConfiguration::SHADING_TYPE_PHONG), fifthShading);
}

TEST(RendererConfigurationTest, TellsTheUseOfVertexColors) {
    // 1. Arrange
    RendererConfiguration plain;
    RendererConfiguration colored;
    colored.setUseVertexColors(TRUE);

    // Action / Assert
    EXPECT_EQ(1, colored.compareTo(plain));
    EXPECT_EQ(-1, plain.compareTo(colored));
    EXPECT_EQ(0, plain.compareTo(plain));
}

VITRAL_TEST_MAIN()
