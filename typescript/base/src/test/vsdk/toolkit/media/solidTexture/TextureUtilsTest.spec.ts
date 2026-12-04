import { describe, expect, it } from "vitest";
import { TextureUtils } from "vsdk/toolkit/media/solidTexture/TextureUtils.js";

describe("TextureUtilsTest", () => {
    it.each([0, 0.25, 3, 3.75, -0.25, -7.5, -1, -2, 1e9])("has the floor of %d", (value) => {
        // Action
        const result = TextureUtils.floorInline(value);

        // Assert
        expect(result).toBe(Math.floor(value));
    });
});
