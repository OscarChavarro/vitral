// Port of java/base/src/test/vsdk/toolkit/render/stereo/StereoChannelTest.java
import { describe, expect, it } from "vitest";
import { StereoChannel } from "vsdk/toolkit/render/stereo/StereoChannel.js";

/**
Exercises the channel arithmetic of the stereo strategies.
*/
describe("StereoChannelTest", () => {
    it("given_channels_when_swappedOrNot_then_eyeFollows", () => {
        // 1. Arrange
        const swapped = true;

        // Action
        const leftOfLeft = StereoChannel.isLeftEye(true, !swapped);
        const leftOfSwappedLeft = StereoChannel.isLeftEye(true, swapped);
        const leftOfSwappedRight = StereoChannel.isLeftEye(false, swapped);

        // Assert
        expect(leftOfLeft).toBe(true);
        expect(leftOfSwappedLeft).toBe(false);
        expect(leftOfSwappedRight).toBe(true);
    });

    it("given_viewport_when_sideBySideComputed_then_halvesForEachEye", () => {
        // 1. Arrange
        const viewport = [10, 20, 301, 200];

        // Action
        const left = StereoChannel.calculateSideBySideViewport(viewport, true);
        const right = StereoChannel.calculateSideBySideViewport(viewport, false);

        // Assert
        expect(Array.from(left)).toEqual([10, 20, 150, 200]);
        expect(Array.from(right)).toEqual([160, 20, 150, 200]);
    });

    it("given_oddHeight_when_interlaceRowsComputed_then_everyOtherRowFromZero", () => {
        // 1. Arrange
        const height = 5;

        // Action
        const rows = StereoChannel.calculateInterlaceMarkedRows(height);

        // Assert
        expect(Array.from(rows)).toEqual([0, 2, 4]);
        expect(StereoChannel.calculateInterlaceMarkedRows(0)).toHaveLength(0);
        expect(StereoChannel.isDrawnOnMarkedRows(false)).toBe(true);
        expect(StereoChannel.isDrawnOnMarkedRows(true)).toBe(false);
    });
});
