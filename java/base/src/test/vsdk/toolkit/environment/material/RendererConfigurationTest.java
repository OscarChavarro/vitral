package vsdk.toolkit.environment.material;

import java.util.List;
import java.util.function.BiConsumer;
import java.util.function.Consumer;
import java.util.function.Predicate;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethod;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.RendererConfigurationController;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectEq;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/material/RendererConfigurationTest.cpp`;
the test methods whose name is that of a cpp test are its port.
*/
class RendererConfigurationTest
{
    @Test
    void CyclesEveryShadingMode()
    {
        // 1. Arrange
        RendererConfiguration quality = new RendererConfiguration();
        quality.setShadingType(RendererConfiguration.SHADING_TYPE_PHONG);
        RendererConfigurationController controller = new RendererConfigurationController(quality);
        KeyEvent event = new KeyEvent();
        event.setKeycode(KeyEvent.KEY_F7);

        // Action
        boolean isFirstEventProcessed = controller.processKeyPressedEvent(event);

        // Assert
        assertThat(isFirstEventProcessed).isTrue();
        expectEq(RendererConfiguration.SHADING_TYPE_COOK_TERRANCE, quality.getShadingType());

        // Action
        boolean isSecondEventProcessed = controller.processKeyPressedEvent(event);

        // Assert
        assertThat(isSecondEventProcessed).isTrue();
        expectEq(RendererConfiguration.SHADING_TYPE_NOLIGHT, quality.getShadingType());

        // Action
        boolean isThirdEventProcessed = controller.processKeyPressedEvent(event);

        // Assert
        assertThat(isThirdEventProcessed).isTrue();
        expectEq(RendererConfiguration.SHADING_TYPE_FLAT, quality.getShadingType());

        // Action
        boolean isFourthEventProcessed = controller.processKeyPressedEvent(event);

        // Assert
        assertThat(isFourthEventProcessed).isTrue();
        expectEq(RendererConfiguration.SHADING_TYPE_GOURAUD, quality.getShadingType());

        // Action
        boolean isFifthEventProcessed = controller.processKeyPressedEvent(event);

        // Assert
        assertThat(isFifthEventProcessed).isTrue();
        expectEq(RendererConfiguration.SHADING_TYPE_PHONG, quality.getShadingType());
    }

    private static final List<BiConsumer<RendererConfiguration, Boolean>> FLAG_SETTERS = List.of(
        RendererConfiguration::setSurfaces, RendererConfiguration::setWires, RendererConfiguration::setBoundingVolume,
        RendererConfiguration::setSelectionCorners, RendererConfiguration::setTexture,
        RendererConfiguration::setBumpMap, RendererConfiguration::setPoints, RendererConfiguration::setNormals,
        RendererConfiguration::setTrianglesNormals, RendererConfiguration::setWithShadows,
        RendererConfiguration::setUseVertexColors);

    private static final List<Predicate<RendererConfiguration>> FLAG_GETTERS = List.of(
        RendererConfiguration::isSurfacesSet, RendererConfiguration::isWiresSet,
        RendererConfiguration::isBoundingVolumeSet, RendererConfiguration::isSelectionCornersSet,
        RendererConfiguration::isTextureSet, RendererConfiguration::isBumpMapSet, RendererConfiguration::isPointsSet,
        RendererConfiguration::isNormalsSet, RendererConfiguration::isTrianglesNormalsSet,
        RendererConfiguration::isWithShadowsSet, RendererConfiguration::getUseVertexColors);

    /** In the same order as the getters; the use of the vertex colors has no change method */
    private static final List<Consumer<RendererConfiguration>> FLAG_CHANGERS = List.of(
        RendererConfiguration::changeSurfaces, RendererConfiguration::changeWires,
        RendererConfiguration::changeBoundingVolume, RendererConfiguration::changeSelectionCorners,
        RendererConfiguration::changeTexture, RendererConfiguration::changeBumpMap,
        RendererConfiguration::changePoints, RendererConfiguration::changeNormals,
        RendererConfiguration::changeTrianglesNormals, RendererConfiguration::changeWithShadows);

    private static List<Boolean> flagsOf(RendererConfiguration quality)
    {
        return FLAG_GETTERS.stream().map(getter -> getter.test(quality)).toList();
    }

    private static RendererConfiguration createWithFlags(int onlyFlagSet)
    {
        RendererConfiguration quality = new RendererConfiguration();
        for ( int i = 0; i < FLAG_SETTERS.size(); i++ ) {
            FLAG_SETTERS.get(i).accept(quality, i == onlyFlagSet);
        }
        return quality;
    }

    private static void expectEqualAttributes(RendererConfiguration expected, RendererConfiguration actual)
    {
        assertThat(flagsOf(actual)).isEqualTo(flagsOf(expected));
        assertThat(actual.getShadingType()).isEqualTo(expected.getShadingType());
        assertThat(actual.getLodHint()).isEqualTo(expected.getLodHint());
        assertThat(actual.getWireColor()).isEqualTo(expected.getWireColor());
        assertThat(actual.getBoundingVolumeColor()).isEqualTo(expected.getBoundingVolumeColor());
        assertThat(actual.getMeshAccelerationMethod()).isEqualTo(expected.getMeshAccelerationMethod());
        assertThat(actual.getVertexNormalSmoothingThresholdDegrees())
            .isEqualTo(expected.getVertexNormalSmoothingThresholdDegrees());
    }

    /** Every attribute is different from the default one */
    private static RendererConfiguration createWithoutDefaults()
    {
        RendererConfiguration quality = new RendererConfiguration();
        for ( int i = 0; i < FLAG_SETTERS.size(); i++ ) {
            FLAG_SETTERS.get(i).accept(quality, !FLAG_GETTERS.get(i).test(quality));
        }
        quality.setShadingType(ShadingType.FLAT);
        quality.setLodHint(7);
        quality.setWireColor(0.1, 0.2, 0.3);
        quality.setBoundingVolumeColor(new ColorRgb(0.4, 0.5, 0.6));
        quality.setVertexNormalSmoothingThresholdDegrees(33.0);
        quality.setMeshAccelerationMethod(TriangleMeshAccelerationMethod.VOXEL_GRID);
        return quality;
    }

    @Test
    void given_aConfiguration_when_settingOneFlag_then_onlyThatOneIsSet()
    {
        for ( int i = 0; i < FLAG_SETTERS.size(); i++ ) {
            // Action
            List<Boolean> flags = flagsOf(createWithFlags(i));

            // Assert
            for ( int j = 0; j < flags.size(); j++ ) {
                assertThat(flags.get(j)).isEqualTo(i == j);
            }
        }
    }

    @Test
    void given_aConfiguration_when_changingAFlagTwice_then_onlyThatOneGoesAndComesBack()
    {
        for ( int i = 0; i < FLAG_CHANGERS.size(); i++ ) {
            // 1. Arrange
            RendererConfiguration quality = createWithFlags(-1);

            // Action
            FLAG_CHANGERS.get(i).accept(quality);
            List<Boolean> once = flagsOf(quality);
            FLAG_CHANGERS.get(i).accept(quality);
            List<Boolean> twice = flagsOf(quality);

            // Assert
            assertThat(once).isEqualTo(flagsOf(createWithFlags(i)));
            assertThat(twice).isEqualTo(flagsOf(createWithFlags(-1)));
        }
    }

    @Test
    void given_aConfiguration_when_cloningIt_then_everyAttributeIsCopied() throws Exception
    {
        // 1. Arrange
        RendererConfiguration quality = createWithoutDefaults();
        RendererConfiguration target = new RendererConfiguration();

        // Action
        RendererConfiguration copy = quality.clone();
        target.clone(quality);

        // Assert
        assertThat(copy).isNotSameAs(quality);
        expectEqualAttributes(quality, copy);
        expectEqualAttributes(quality, target);
    }

    @Test
    void given_configurationsThatDifferInOneFlag_when_comparingThem_then_theyAreNotEqual()
    {
        // 1. Arrange
        RendererConfiguration none = createWithFlags(-1);

        for ( int i = 0; i < FLAG_SETTERS.size(); i++ ) {
            RendererConfiguration one = createWithFlags(i);

            // Action / Assert
            assertThat(one.compareTo(none)).isEqualTo(1);
            assertThat(none.compareTo(one)).isEqualTo(-1);
            assertThat(one.compareTo(createWithFlags(i))).isZero();
        }
    }

    // All the flags together weigh less than a shading type, and all the
    // shading types less than one degree of the threshold
    @Test
    void given_configurations_when_comparingThem_then_theThresholdGoesFirstAndThenTheShadingType()
    {
        // 1. Arrange
        RendererConfiguration flags = new RendererConfiguration();
        FLAG_SETTERS.forEach(setter -> setter.accept(flags, true));
        flags.setShadingType(ShadingType.FLAT);
        RendererConfiguration shading = createWithFlags(-1);
        shading.setShadingType(ShadingType.GOURAUD);
        RendererConfiguration threshold = createWithFlags(-1);
        threshold.setShadingType(ShadingType.NOLIGHT);
        threshold.setVertexNormalSmoothingThresholdDegrees(16.0);

        // Action / Assert
        assertThat(shading.compareTo(flags)).isEqualTo(1);
        assertThat(threshold.compareTo(shading)).isEqualTo(1);
        assertThat(flags.compareTo(threshold)).isEqualTo(-1);
    }

    @ParameterizedTest
    @CsvSource({"-3, 0", "0, 0", "42.5, 42.5", "180, 180", "181, 180", "Infinity, 180", "NaN, 15"})
    void given_aSmoothingThreshold_when_settingIt_then_itIsKeptInItsRange(double degrees, double expected)
    {
        // 1. Arrange
        RendererConfiguration quality = new RendererConfiguration();

        // Action
        quality.setVertexNormalSmoothingThresholdDegrees(degrees);

        // Assert
        assertThat(quality.getVertexNormalSmoothingThresholdDegrees()).isEqualTo(expected);
    }

    @Test
    void given_aNullShadingType_when_settingIt_then_gouraudIsUsed()
    {
        // 1. Arrange
        RendererConfiguration quality = new RendererConfiguration();
        quality.setShadingType(ShadingType.PHONG);

        // Action
        quality.setShadingType(null);

        // Assert
        assertThat(quality.getShadingTypeEnum()).isSameAs(ShadingType.GOURAUD);
    }

    @Test
    void given_aWireColor_when_settingItAsAnObject_then_itIsCopied()
    {
        // 1. Arrange
        RendererConfiguration quality = new RendererConfiguration();
        ColorRgb color = new ColorRgb(0.3, 0.2, 0.1);

        // Action
        quality.setWireColor(color);

        // Assert
        assertThat(quality.getWireColor()).isEqualTo(color);
    }

    @ParameterizedTest
    @CsvSource({"0, LIGHTING DISABLED", "1, FLAT", "2, GOURAUD", "3, PHONG", "4, COOK-TERRANCE", "9, INVALID!"})
    void given_aShadingType_when_describingTheConfiguration_then_itIsNamed(int code, String name)
    {
        // 1. Arrange
        RendererConfiguration quality = new RendererConfiguration();
        quality.setShadingType(code);

        // Action
        String text = quality.toString();

        // Assert
        assertThat(text).contains("Shading type: " + name);
    }

    @Test
    void given_oneFlagSet_when_describingTheConfiguration_then_onlyItsLineIsOn()
    {
        // 1. Arrange
        List<String> labels = List.of("Draw surfaces", "Draw wires", "Draw bounding volume", "Draw selection corners",
            "With texture", "With bump map", "Draw points", "Draw normals", "Draw triangles normals", "With shadows");

        for ( int i = 0; i < labels.size(); i++ ) {
            // Action
            String text = createWithFlags(i).toString();

            // Assert
            for ( int j = 0; j < labels.size(); j++ ) {
                assertThat(text).contains("- " + labels.get(j) + ": " + (i == j ? "ON" : "OFF") + "\n");
            }
        }
    }
}
