package vsdk.toolkit.gui;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.material.RendererConfiguration;

import static org.assertj.core.api.Assertions.assertThat;

/**
The function keys that change what a renderer draws.
*/
class RendererConfigurationControllerTest
{
    private static KeyEvent key(int keycode)
    {
        KeyEvent event = new KeyEvent();
        event.setKeycode(keycode);
        return event;
    }

    @Test
    void given_toggleKeys_when_pressedOnceAndTwice_then_switchTheirFeaturesAndBack()
    {
        // 1. Arrange
        RendererConfiguration quality = new RendererConfiguration();
        RendererConfigurationController controller =
            new RendererConfigurationController(quality);
        int[] keys = {KeyEvent.KEY_F1, KeyEvent.KEY_F2, KeyEvent.KEY_F3,
            KeyEvent.KEY_F4, KeyEvent.KEY_F5, KeyEvent.KEY_F6, KeyEvent.KEY_F8,
            KeyEvent.KEY_F9, KeyEvent.KEY_F10};

        for ( int i = 0; i < keys.length; i++ ) {
            // Action
            boolean updated = controller.processKeyPressedEvent(key(keys[i]));

            // Assert
            assertThat(updated).isTrue();
        }
        assertThat(quality.isPointsSet()).isTrue();
        assertThat(quality.isWiresSet()).isTrue();
        assertThat(quality.isSurfacesSet()).isFalse();
        assertThat(quality.isBoundingVolumeSet()).isTrue();
        assertThat(quality.isNormalsSet()).isTrue();
        assertThat(quality.isTrianglesNormalsSet()).isTrue();
        assertThat(quality.isTextureSet()).isFalse();
        assertThat(quality.isBumpMapSet()).isTrue();
        assertThat(quality.isWithShadowsSet()).isTrue();
        assertThat(quality.getShadingType())
            .isEqualTo(RendererConfiguration.SHADING_TYPE_GOURAUD);

        // Action
        for ( int i = 0; i < keys.length; i++ ) {
            controller.processKeyPressedEvent(key(keys[i]));
        }

        // Assert
        assertThat(quality.toString()).isEqualTo(new RendererConfiguration().toString());
    }

    @Test
    void given_shadingTypes_when_pressingF7_then_cyclesThemAndAnUnknownOneGoesToNoLight()
    {
        // 1. Arrange
        RendererConfiguration quality = new RendererConfiguration();
        RendererConfigurationController controller =
            new RendererConfigurationController(quality);
        int[] expected = {RendererConfiguration.SHADING_TYPE_PHONG,
            RendererConfiguration.SHADING_TYPE_COOK_TERRANCE,
            RendererConfiguration.SHADING_TYPE_NOLIGHT,
            RendererConfiguration.SHADING_TYPE_FLAT,
            RendererConfiguration.SHADING_TYPE_GOURAUD};

        for ( int i = 0; i < expected.length; i++ ) {
            // Action
            boolean updated = controller.processKeyPressedEvent(key(KeyEvent.KEY_F7));

            // Assert
            assertThat(updated).isTrue();
            assertThat(quality.getShadingType()).isEqualTo(expected[i]);
        }

        // Action
        quality.setShadingType(7);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_F7));

        // Assert
        assertThat(quality.getShadingType())
            .isEqualTo(RendererConfiguration.SHADING_TYPE_NOLIGHT);
    }

    @Test
    void given_textureOn_when_pressingTAndThenLowercaseT_then_togglesTheTextureOffAndOn()
    {
        // 1. Arrange
        RendererConfiguration quality = new RendererConfiguration();
        RendererConfigurationController controller =
            new RendererConfigurationController(quality);
        final boolean before = quality.isTextureSet();

        // Action
        boolean updated = controller.processKeyPressedEvent(key(KeyEvent.KEY_T));

        // Assert
        assertThat(updated).isTrue();
        assertThat(quality.isTextureSet()).isNotEqualTo(before);

        // Action
        updated = controller.processKeyPressedEvent(key(KeyEvent.KEY_t));

        // Assert
        assertThat(updated).isTrue();
        assertThat(quality.isTextureSet()).isEqualTo(before);
        assertThat(quality.toString()).isEqualTo(new RendererConfiguration().toString());
    }

    @Test
    void given_otherKeysReleasesOrNoConfiguration_when_processed_then_changeNothing()
    {
        // 1. Arrange
        RendererConfiguration quality = new RendererConfiguration();
        RendererConfigurationController controller =
            new RendererConfigurationController();
        String before = quality.toString();

        // Action
        boolean withoutConfiguration =
            controller.processKeyPressedEvent(key(KeyEvent.KEY_F1));
        controller.setRendererConfiguration(quality);
        boolean otherKey = controller.processKeyPressedEvent(key(KeyEvent.KEY_F11));
        boolean released = controller.processKeyReleasedEvent(key(KeyEvent.KEY_F1));

        // Assert
        assertThat(withoutConfiguration).isFalse();
        assertThat(otherKey).isFalse();
        assertThat(released).isFalse();
        assertThat(quality.toString()).isEqualTo(before);
    }
}
