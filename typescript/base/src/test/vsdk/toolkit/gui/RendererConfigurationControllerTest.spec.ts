import { describe, expect, it } from "vitest";
import { RendererConfiguration } from "vsdk/toolkit/environment/material/RendererConfiguration.js";
import { KeyEvent } from "vsdk/toolkit/gui/KeyEvent.js";
import { RendererConfigurationController } from "vsdk/toolkit/gui/RendererConfigurationController.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/RendererConfigurationControllerTest.java`.
The function keys that change what a renderer draws.
*/
function key(keycode: number): KeyEvent {
    const event = new KeyEvent();
    event.setKeycode(keycode);
    return event;
}

describe("RendererConfigurationControllerTest", () => {
    it("given_toggleKeys_when_pressedOnceAndTwice_then_switchTheirFeaturesAndBack", () => {
        // 1. Arrange
        const quality = new RendererConfiguration();
        const controller = new RendererConfigurationController(quality);
        const keys = [
            KeyEvent.KEY_F1,
            KeyEvent.KEY_F2,
            KeyEvent.KEY_F3,
            KeyEvent.KEY_F4,
            KeyEvent.KEY_F5,
            KeyEvent.KEY_F6,
            KeyEvent.KEY_F8,
            KeyEvent.KEY_F9,
            KeyEvent.KEY_F10,
        ];

        for (const k of keys) {
            // Action
            const updated = controller.processKeyPressedEvent(key(k));

            // Assert
            expect(updated).toBe(true);
        }
        expect(quality.isPointsSet()).toBe(true);
        expect(quality.isWiresSet()).toBe(true);
        expect(quality.isSurfacesSet()).toBe(false);
        expect(quality.isBoundingVolumeSet()).toBe(true);
        expect(quality.isNormalsSet()).toBe(true);
        expect(quality.isTrianglesNormalsSet()).toBe(true);
        expect(quality.isTextureSet()).toBe(false);
        expect(quality.isBumpMapSet()).toBe(true);
        expect(quality.isWithShadowsSet()).toBe(true);
        expect(quality.getShadingType()).toBe(RendererConfiguration.SHADING_TYPE_GOURAUD);

        // Action
        for (const k of keys) {
            controller.processKeyPressedEvent(key(k));
        }

        // Assert
        expect(quality.toString()).toBe(new RendererConfiguration().toString());
    });

    it("given_shadingTypes_when_pressingF7_then_cyclesThemAndAnUnknownOneGoesToNoLight", () => {
        // 1. Arrange
        const quality = new RendererConfiguration();
        const controller = new RendererConfigurationController(quality);
        const expected = [
            RendererConfiguration.SHADING_TYPE_PHONG,
            RendererConfiguration.SHADING_TYPE_COOK_TERRANCE,
            RendererConfiguration.SHADING_TYPE_NOLIGHT,
            RendererConfiguration.SHADING_TYPE_FLAT,
            RendererConfiguration.SHADING_TYPE_GOURAUD,
        ];

        for (const shadingType of expected) {
            // Action
            const updated = controller.processKeyPressedEvent(key(KeyEvent.KEY_F7));

            // Assert
            expect(updated).toBe(true);
            expect(quality.getShadingType()).toBe(shadingType);
        }

        // Action
        quality.setShadingType(7);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_F7));

        // Assert
        expect(quality.getShadingType()).toBe(RendererConfiguration.SHADING_TYPE_NOLIGHT);
    });

    it("given_textureOn_when_pressingTAndThenLowercaseT_then_togglesTheTextureOffAndOn", () => {
        // 1. Arrange
        const quality = new RendererConfiguration();
        const controller = new RendererConfigurationController(quality);
        const before = quality.isTextureSet();

        // Action
        let updated = controller.processKeyPressedEvent(key(KeyEvent.KEY_T));

        // Assert
        expect(updated).toBe(true);
        expect(quality.isTextureSet()).not.toBe(before);

        // Action
        updated = controller.processKeyPressedEvent(key(KeyEvent.KEY_t));

        // Assert
        expect(updated).toBe(true);
        expect(quality.isTextureSet()).toBe(before);
        expect(quality.toString()).toBe(new RendererConfiguration().toString());
    });

    it("given_otherKeysReleasesOrNoConfiguration_when_processed_then_changeNothing", () => {
        // 1. Arrange
        const quality = new RendererConfiguration();
        const controller = new RendererConfigurationController();
        const before = quality.toString();

        // Action
        const withoutConfiguration = controller.processKeyPressedEvent(key(KeyEvent.KEY_F1));
        controller.setRendererConfiguration(quality);
        const otherKey = controller.processKeyPressedEvent(key(KeyEvent.KEY_F11));
        const released = controller.processKeyReleasedEvent(key(KeyEvent.KEY_F1));

        // Assert
        expect(withoutConfiguration).toBe(false);
        expect(otherKey).toBe(false);
        expect(released).toBe(false);
        expect(quality.toString()).toBe(before);
    });
});
