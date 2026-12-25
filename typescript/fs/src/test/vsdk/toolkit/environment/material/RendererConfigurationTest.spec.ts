// Port of cpp/base/src/test/vsdk/toolkit/environment/material/RendererConfigurationTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectTrue } from "../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { RendererConfiguration } from "@vitral/base/vsdk/toolkit/environment/material/RendererConfiguration";
import { KeyEvent } from "@vitral/base/vsdk/toolkit/gui/KeyEvent";
import { RendererConfigurationController } from "@vitral/base/vsdk/toolkit/gui/RendererConfigurationController";

describe("RendererConfigurationTest", () => {
    it("CyclesEveryShadingMode", () => {
        // 1. Arrange
        const quality = new RendererConfiguration();
        quality.setShadingType(RendererConfiguration.SHADING_TYPE_PHONG);
        const controller = new RendererConfigurationController(quality);
        const event = new KeyEvent();
        event.setKeycode(KeyEvent.KEY_F7);

        // Action
        const isFirstProcessed = controller.processKeyPressedEvent(event);

        // Assert
        expectTrue(isFirstProcessed);
        expectEq(RendererConfiguration.SHADING_TYPE_COOK_TERRANCE, quality.getShadingType());

        // Action
        const isSecondProcessed = controller.processKeyPressedEvent(event);

        // Assert
        expectTrue(isSecondProcessed);
        expectEq(RendererConfiguration.SHADING_TYPE_NOLIGHT, quality.getShadingType());

        // Action
        const isThirdProcessed = controller.processKeyPressedEvent(event);

        // Assert
        expectTrue(isThirdProcessed);
        expectEq(RendererConfiguration.SHADING_TYPE_FLAT, quality.getShadingType());

        // Action
        const isFourthProcessed = controller.processKeyPressedEvent(event);

        // Assert
        expectTrue(isFourthProcessed);
        expectEq(RendererConfiguration.SHADING_TYPE_GOURAUD, quality.getShadingType());

        // Action
        const isFifthProcessed = controller.processKeyPressedEvent(event);

        // Assert
        expectTrue(isFifthProcessed);
        expectEq(RendererConfiguration.SHADING_TYPE_PHONG, quality.getShadingType());
    });

    it("copies the hint of the level of detail", () => {
        // 1. Arrange
        const quality = new RendererConfiguration();
        const target = new RendererConfiguration();
        quality.setLodHint(7);

        // Action
        target.clone(quality);

        // Assert
        expectEq(7, target.getLodHint());
        expectEq(7, quality.clone().getLodHint());
    });

    it("tells the use of vertex colors", () => {
        // 1. Arrange
        const plain = new RendererConfiguration();
        const colored = new RendererConfiguration();
        colored.setUseVertexColors(true);

        // Action / Assert
        expectEq(1, colored.compareTo(plain));
        expectEq(-1, plain.compareTo(colored));
        expectEq(0, plain.compareTo(plain));
    });
});
