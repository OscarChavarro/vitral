#include <stdlib.h>
#include <limits>
#include <string>
#include <vector>
#include <gtest/gtest.h>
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
    const bool keyConsumed1 = controller.processKeyPressedEvent(event);

    // Assert
    ASSERT_TRUE(keyConsumed1);
    EXPECT_EQ(static_cast<int>(RendererConfiguration::SHADING_TYPE_COOK_TERRANCE), quality.getShadingType());

    // Action
    const bool keyConsumed2 = controller.processKeyPressedEvent(event);

    // Assert
    ASSERT_TRUE(keyConsumed2);
    EXPECT_EQ(static_cast<int>(RendererConfiguration::SHADING_TYPE_NOLIGHT), quality.getShadingType());

    // Action
    const bool keyConsumed3 = controller.processKeyPressedEvent(event);

    // Assert
    ASSERT_TRUE(keyConsumed3);
    EXPECT_EQ(static_cast<int>(RendererConfiguration::SHADING_TYPE_FLAT), quality.getShadingType());

    // Action
    const bool keyConsumed4 = controller.processKeyPressedEvent(event);

    // Assert
    ASSERT_TRUE(keyConsumed4);
    EXPECT_EQ(static_cast<int>(RendererConfiguration::SHADING_TYPE_GOURAUD), quality.getShadingType());

    // Action
    const bool keyConsumed5 = controller.processKeyPressedEvent(event);

    // Assert
    ASSERT_TRUE(keyConsumed5);
    EXPECT_EQ(static_cast<int>(RendererConfiguration::SHADING_TYPE_PHONG), quality.getShadingType());
}

TEST(RendererConfigurationTest, TellsTheUseOfVertexColors) {
    // 1. Arrange
    RendererConfiguration plain;
    RendererConfiguration colored;
    colored.setUseVertexColors(true);

    // Action / Assert
    EXPECT_EQ(1, colored.compareTo(plain));
    EXPECT_EQ(-1, plain.compareTo(colored));
    EXPECT_EQ(0, plain.compareTo(plain));
}


// Cases of `java/base/src/test/vsdk/toolkit/environment/material/RendererConfigurationTest.java`

namespace {

typedef RendererConfiguration Quality;

const int FLAGS = 11;

void (Quality::*const FLAG_SETTERS[FLAGS])(bool) = {
    &Quality::setSurfaces, &Quality::setWires, &Quality::setBoundingVolume, &Quality::setSelectionCorners,
    &Quality::setTexture, &Quality::setBumpMap, &Quality::setPoints, &Quality::setNormals,
    &Quality::setTrianglesNormals, &Quality::setWithShadows, &Quality::setUseVertexColors};

bool (Quality::*const FLAG_GETTERS[FLAGS])() const = {
    &Quality::isSurfacesSet, &Quality::isWiresSet, &Quality::isBoundingVolumeSet, &Quality::isSelectionCornersSet,
    &Quality::isTextureSet, &Quality::isBumpMapSet, &Quality::isPointsSet, &Quality::isNormalsSet,
    &Quality::isTrianglesNormalsSet, &Quality::isWithShadowsSet, &Quality::getUseVertexColors};

// In the same order as the getters; the use of the vertex colors has no change method
const int CHANGERS = 10;
void (Quality::*const FLAG_CHANGERS[CHANGERS])() = {
    &Quality::changeSurfaces, &Quality::changeWires, &Quality::changeBoundingVolume,
    &Quality::changeSelectionCorners, &Quality::changeTexture, &Quality::changeBumpMap, &Quality::changePoints,
    &Quality::changeNormals, &Quality::changeTrianglesNormals, &Quality::changeWithShadows};

std::vector<bool> flagsOf(const Quality &quality) {
    std::vector<bool> flags;
    for ( int i = 0; i < FLAGS; i++ ) {
        flags.push_back((quality.*FLAG_GETTERS[i])());
    }
    return flags;
}

std::vector<bool> onlyFlag(int position) {
    std::vector<bool> flags(FLAGS, false);
    if ( position >= 0 ) {
        flags[position] = true;
    }
    return flags;
}

Quality createWithFlags(int onlyFlagSet) {
    Quality quality;
    for ( int i = 0; i < FLAGS; i++ ) {
        (quality.*FLAG_SETTERS[i])(i == onlyFlagSet);
    }
    return quality;
}

void expectSameColor(const ColorRgb &expected, const ColorRgb &actual) {
    EXPECT_EQ(expected.getR(), actual.getR());
    EXPECT_EQ(expected.getG(), actual.getG());
    EXPECT_EQ(expected.getB(), actual.getB());
}

void expectEqualAttributes(const Quality &expected, const Quality &actual) {
    EXPECT_EQ(flagsOf(expected), flagsOf(actual));
    EXPECT_EQ(expected.getShadingType(), actual.getShadingType());
    EXPECT_EQ(expected.getLodHint(), actual.getLodHint());
    expectSameColor(expected.getWireColor(), actual.getWireColor());
    expectSameColor(expected.getBoundingVolumeColor(), actual.getBoundingVolumeColor());
    EXPECT_EQ(expected.getMeshAccelerationMethod(), actual.getMeshAccelerationMethod());
    EXPECT_EQ(expected.getVertexNormalSmoothingThresholdDegrees(), actual.getVertexNormalSmoothingThresholdDegrees());
}

// Every attribute is different from the default one
Quality createWithoutDefaults() {
    Quality quality;
    for ( int i = 0; i < FLAGS; i++ ) {
        (quality.*FLAG_SETTERS[i])(!(quality.*FLAG_GETTERS[i])());
    }
    quality.setShadingType(SHADING_FLAT);
    quality.setLodHint(7);
    quality.setWireColor(0.1, 0.2, 0.3);
    quality.setBoundingVolumeColor(ColorRgb(0.4, 0.5, 0.6));
    quality.setVertexNormalSmoothingThresholdDegrees(33.0);
    quality.setMeshAccelerationMethod(TriangleMeshAccelerationMethod::VOXEL_GRID);
    return quality;
}

bool contains(const std::string &text, const std::string &part) {
    return text.find(part) != std::string::npos;
}

}

TEST(RendererConfigurationTest, given_aConfiguration_when_settingOneFlag_then_onlyThatOneIsSet) {
    for ( int i = 0; i < FLAGS; i++ ) {
        // Action / Assert
        EXPECT_EQ(onlyFlag(i), flagsOf(createWithFlags(i))) << i;
    }
}

TEST(RendererConfigurationTest, given_aConfiguration_when_changingAFlagTwice_then_onlyThatOneGoesAndComesBack) {
    for ( int i = 0; i < CHANGERS; i++ ) {
        // 1. Arrange
        Quality quality = createWithFlags(-1);

        // Action
        (quality.*FLAG_CHANGERS[i])();
        const std::vector<bool> once = flagsOf(quality);
        (quality.*FLAG_CHANGERS[i])();
        const std::vector<bool> twice = flagsOf(quality);

        // Assert
        EXPECT_EQ(onlyFlag(i), once) << i;
        EXPECT_EQ(onlyFlag(-1), twice) << i;
    }
}

TEST(RendererConfigurationTest, given_aConfiguration_when_cloningIt_then_everyAttributeIsCopied) {
    // 1. Arrange
    const Quality quality = createWithoutDefaults();
    Quality target;

    // Action
    const Quality copy = quality.clone();
    target.cloneFrom(quality);

    // Assert
    expectEqualAttributes(quality, copy);
    expectEqualAttributes(quality, target);
    EXPECT_EQ(7, copy.getLodHint());
    EXPECT_EQ(33.0, copy.getVertexNormalSmoothingThresholdDegrees());
}

TEST(RendererConfigurationTest, given_configurationsThatDifferInOneFlag_when_comparingThem_then_theyAreNotEqual) {
    // 1. Arrange
    const Quality none = createWithFlags(-1);

    for ( int i = 0; i < FLAGS; i++ ) {
        const Quality one = createWithFlags(i);

        // Action / Assert
        EXPECT_EQ(1, one.compareTo(none)) << i;
        EXPECT_EQ(-1, none.compareTo(one)) << i;
        EXPECT_EQ(0, one.compareTo(createWithFlags(i))) << i;
    }
}

// All the flags together weigh less than a shading type, and all the shading
// types less than one degree of the threshold
TEST(RendererConfigurationTest,
     given_configurations_when_comparingThem_then_theThresholdGoesFirstAndThenTheShadingType) {
    // 1. Arrange
    Quality flags;
    for ( int i = 0; i < FLAGS; i++ ) {
        (flags.*FLAG_SETTERS[i])(true);
    }
    flags.setShadingType(SHADING_FLAT);
    Quality shading = createWithFlags(-1);
    shading.setShadingType(SHADING_GOURAUD);
    Quality threshold = createWithFlags(-1);
    threshold.setShadingType(SHADING_NOLIGHT);
    threshold.setVertexNormalSmoothingThresholdDegrees(16.0);

    // Action / Assert
    EXPECT_EQ(1, shading.compareTo(flags));
    EXPECT_EQ(1, threshold.compareTo(shading));
    EXPECT_EQ(-1, flags.compareTo(threshold));
}

TEST(RendererConfigurationTest, given_aSmoothingThreshold_when_settingIt_then_itIsKeptInItsRange) {
    // 1. Arrange
    const double cases[][2] = {
        {-3, 0}, {0, 0}, {42.5, 42.5}, {180, 180}, {181, 180},
        {std::numeric_limits<double>::infinity(), 180}, {std::numeric_limits<double>::quiet_NaN(), 15}};

    for ( const double *c : cases ) {
        Quality quality;

        // Action
        quality.setVertexNormalSmoothingThresholdDegrees(c[0]);

        // Assert
        EXPECT_EQ(c[1], quality.getVertexNormalSmoothingThresholdDegrees()) << c[0];
    }
}

TEST(RendererConfigurationTest, given_aWireColor_when_settingItAsAnObject_then_itIsCopied) {
    // 1. Arrange
    Quality quality;
    const ColorRgb color(0.3, 0.2, 0.1);

    // Action
    quality.setWireColor(color);

    // Assert
    expectSameColor(color, quality.getWireColor());
}

TEST(RendererConfigurationTest, given_aShadingType_when_describingTheConfiguration_then_itIsNamed) {
    // 1. Arrange
    const struct { int code; const char *name; } cases[] = {
        {0, "LIGHTING DISABLED"}, {1, "FLAT"}, {2, "GOURAUD"}, {3, "PHONG"}, {4, "COOK-TERRANCE"}, {9, "INVALID!"}};

    for ( const auto &c : cases ) {
        Quality quality;
        quality.setShadingType(c.code);

        // Action
        const std::string text = quality.toString().c_str();

        // Assert
        EXPECT_TRUE(contains(text, std::string("Shading type: ") + c.name)) << text;
    }
}

TEST(RendererConfigurationTest, given_oneFlagSet_when_describingTheConfiguration_then_onlyItsLineIsOn) {
    // 1. Arrange
    const std::string labels[CHANGERS] = {
        "Draw surfaces", "Draw wires", "Draw bounding volume", "Draw selection corners", "With texture",
        "With bump map", "Draw points", "Draw normals", "Draw triangles normals", "With shadows"};

    for ( int i = 0; i < CHANGERS; i++ ) {
        // Action
        const std::string text = createWithFlags(i).toString().c_str();

        // Assert
        for ( int j = 0; j < CHANGERS; j++ ) {
            EXPECT_TRUE(contains(text, "- " + labels[j] + ": " + (i == j ? "ON" : "OFF") + "\n")) << text;
        }
    }
}

TEST(RendererConfigurationTest, given_thePolygonalApproximationOnGpu_when_changed_then_isPartOfTheConfiguration) {
    // Arrange
    RendererConfiguration configuration;
    RendererConfiguration copy;
    const bool initial = configuration.isUsePolygonalApproximationOnGpuSet();

    // Action
    configuration.changeUsePolygonalApproximationOnGpu();
    const int differenceBeforeCopying = configuration.compareTo(copy);
    copy.cloneFrom(configuration);

    // Assert
    EXPECT_FALSE(initial);
    EXPECT_TRUE(configuration.isUsePolygonalApproximationOnGpuSet());
    EXPECT_NE(0, differenceBeforeCopying);
    EXPECT_TRUE(copy.isUsePolygonalApproximationOnGpuSet());
    EXPECT_EQ(0, configuration.compareTo(copy));
}
