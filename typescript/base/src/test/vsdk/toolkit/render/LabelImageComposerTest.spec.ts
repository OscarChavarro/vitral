// Port of java/base/src/test/vsdk/toolkit/render/LabelImageComposerTest.java
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { LabelImageComposer } from "vsdk/toolkit/render/LabelImageComposer.js";

/**
Exercises the technology independent steps of the label image providers.
*/
describe("LabelImageComposerTest", () => {
    it("given_multibyteText_when_decoded_then_codePoints", () => {
        // 1. Arrange
        const text = new TextEncoder().encode("añ€\u{1F600}");

        // Action
        const codePoints = LabelImageComposer.decodeUtf8(text);

        // Assert
        expect(codePoints).toEqual([0x61, 0xf1, 0x20ac, 0x1f600]);
    });

    it("given_textWithZeroByte_when_decoded_then_endsThere", () => {
        // 1. Arrange
        const text = new Int8Array(["a".charCodeAt(0), "b".charCodeAt(0), 0, "c".charCodeAt(0)]);

        // Action
        const codePoints = LabelImageComposer.decodeUtf8(text);

        // Assert
        expect(codePoints).toEqual(["a".charCodeAt(0), "b".charCodeAt(0)]);
    });

    it("given_metrics_when_sizeComputed_then_marginsAddedAndAtLeastOne", () => {
        // 1. Arrange
        const textWidth = 30;

        // Action
        const width = LabelImageComposer.calculateLabelWidth(textWidth);
        const height = LabelImageComposer.calculateLabelHeight(11, 3);

        // Assert
        expect(width).toBe(34);
        expect(height).toBe(18);
        expect(LabelImageComposer.calculateLabelWidth(-10)).toBe(1);
    });

    it("given_overlappingGlyphs_when_added_then_maximumCoverageClipped", () => {
        // 1. Arrange
        const coverage = new Int32Array(3 * 2);
        const glyph = new Int32Array([100, 200, 50, 10]);

        // Action
        LabelImageComposer.addGlyphCoverage(coverage, 3, 2, glyph, 2, 2, 2, 0, 0);
        LabelImageComposer.addGlyphCoverage(coverage, 3, 2, glyph, 2, 2, 2, 1, 1);
        LabelImageComposer.addGlyphCoverage(coverage, 3, 2, glyph, 2, 2, 2, -1, -1);

        // Assert
        // The second pass covers (1, 1) and (2, 1); the third only (0, 0)
        expect(Array.from(coverage)).toEqual([100, 200, 0, 50, 100, 200]);
    });

    it("given_coverage_when_composed_then_colorWithCoverageAlphaBottomRowFirst", () => {
        // 1. Arrange
        const coverage = new Int32Array([255, 0, 128, 64]);
        const color = new ColorRgb(1.0, 0.5, 0.0);

        // Action
        const image = LabelImageComposer.composeCoverageImage(coverage, 2, 2, color);

        // Assert
        const rgba = image.getRawImage();
        expect(image.getXSize()).toBe(2);
        expect(rgba[0]! & 0xff).toBe(255);
        expect(rgba[1]! & 0xff).toBe(127);
        expect(rgba[2]! & 0xff).toBe(0);
        // The first image row is the last coverage row
        expect(rgba[3]! & 0xff).toBe(128);
        expect(rgba[7]! & 0xff).toBe(64);
        expect(rgba[11]! & 0xff).toBe(255);
        expect(rgba[15]! & 0xff).toBe(0);
    });
});
