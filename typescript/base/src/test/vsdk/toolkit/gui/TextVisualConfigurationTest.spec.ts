import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { TextVisualConfiguration } from "vsdk/toolkit/gui/TextVisualConfiguration.js";
import { RGBAImageUncompressed } from "vsdk/toolkit/media/image/RGBAImageUncompressed.js";

/**
Translation of
`java/base/src/test/vsdk/toolkit/gui/TextVisualConfigurationTest.java`.
The visual characteristics of text: font, colors, border and the images of
the characters already drawn.
*/
describe("TextVisualConfigurationTest", () => {
    it("given_newConfiguration_when_created_then_isWhiteOnBlackWithoutFont", () => {
        // Action
        const configuration = new TextVisualConfiguration();

        // Assert
        expect(configuration.getFontName()).toBeNull();
        expect(configuration.getFontSize()).toBe(16);
        expect(configuration.getBorderSize()).toBe(1);
        expect(configuration.getForegroundColor().getR()).toBe(1.0);
        expect(configuration.getForegroundColor().getG()).toBe(1.0);
        expect(configuration.getForegroundColor().getB()).toBe(1.0);
        expect(configuration.getBackgroundColor().getR()).toBe(0.0);
        expect(configuration.getBackgroundColor().getG()).toBe(0.0);
        expect(configuration.getBackgroundColor().getB()).toBe(0.0);
        expect(configuration.getCharacterSprites().isEmpty()).toBe(true);
    });

    it("given_changedConfiguration_when_readingIt_then_givesTheNewValues", () => {
        // 1. Arrange
        const configuration = new TextVisualConfiguration();
        const red = new ColorRgb(1, 0, 0);
        const blue = new ColorRgb(0, 0, 1);
        const sprite = new RGBAImageUncompressed();

        // Action
        configuration.setFontName("Courier");
        configuration.setFontSize(24);
        configuration.setBorderSize(3);
        configuration.setForegroundColor(red);
        configuration.setBackgroundColor(blue);
        configuration.getCharacterSprites().put("A", sprite);

        // Assert
        expect(configuration.getFontName()).toBe("Courier");
        expect(configuration.getFontSize()).toBe(24);
        expect(configuration.getBorderSize()).toBe(3);
        expect(configuration.getForegroundColor()).toBe(red);
        expect(configuration.getBackgroundColor()).toBe(blue);
        expect(configuration.getCharacterSprites().get("A")).toBe(sprite);
        expect(configuration.getCharacterSprites().size()).toBe(1);
    });
});
