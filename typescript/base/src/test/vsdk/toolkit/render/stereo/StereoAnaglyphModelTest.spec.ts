// Port of java/base/src/test/vsdk/toolkit/render/stereo/StereoAnaglyphModelTest.java
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { StereoAnaglyphModel } from "vsdk/toolkit/render/stereo/StereoAnaglyphModel.js";

function expectCloseTo(actual: number, expected: number): void {
    expect(Math.abs(actual - expected)).toBeLessThanOrEqual(1e-12);
}

/**
Exercises the colors of the anaglyph stereo strategy.
*/
describe("StereoAnaglyphModelTest", () => {
    it("given_defaultModel_when_queried_then_redLeftBlueRightBlended", () => {
        // 1. Arrange
        const model = new StereoAnaglyphModel();

        // Action
        const leftBlend = model.calculateBlendColor(true);

        // Assert
        expect(model.isColorBlendMethod()).toBe(true);
        expect(model.getEyeColor(true)).toBe(StereoAnaglyphModel.DEFAULT_LEFT_COLOR);
        expect(model.getEyeColor(false)).toBe(StereoAnaglyphModel.DEFAULT_RIGHT_COLOR);
        expectCloseTo(leftBlend.r(), 0);
        expectCloseTo(leftBlend.g(), 1);
        expectCloseTo(leftBlend.b(), 1);
    });

    it("given_maskMethod_when_masksComputed_then_channelsAboveOneHalf", () => {
        // 1. Arrange
        const model = new StereoAnaglyphModel();
        model.setBlendingMethod(false, new ColorRgb(0.9, 0.5, 0.1), new ColorRgb(0.2, 0.6, 0.7));

        // Action
        const left = model.calculateColorMask(true);
        const right = model.calculateColorMask(false);

        // Assert
        expect(model.isColorBlendMethod()).toBe(false);
        expect(left).toEqual([true, false, false]);
        expect(right).toEqual([false, true, true]);
    });
});
