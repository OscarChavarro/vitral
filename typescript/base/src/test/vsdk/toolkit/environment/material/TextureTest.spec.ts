import { describe, expect, it } from "vitest";
import { Texture } from "vsdk/toolkit/environment/material/Texture.js";

describe("TextureTest", () => {
    it("keeps a constant level", () => {
        // 1. Arrange
        const texture = new Texture(3, 2, 1, new Array<number>(6).fill(255));

        for (let t = 0.05; t < 1; t += 0.1) {
            // Action
            const color = texture.evaluateColor(t, 1 - t * t);

            // Assert
            for (const level of [color.getR(), color.getG(), color.getB()]) expect(level).toBeCloseTo(1, 12);
        }
    });

    // The fractional part of -1e-18 is rounded to 1, the place of the first texel
    it.each([1, 2, 5])("takes the first texel of %d at tiny negative coordinates", (size) => {
        // 1. Arrange
        const data = Array.from({ length: size * size }, (_, i) => 200 - 5 * i);
        const texture = new Texture(size, size, 1, data);

        // Action
        const color = texture.evaluateColor(-1e-18, -1e-18);

        // Assert
        expect(color.getR()).toBeGreaterThan(0);
        expect(color.getR()).toBeCloseTo(texture.evaluateColor(0, 0).getR(), 12);
    });
});
