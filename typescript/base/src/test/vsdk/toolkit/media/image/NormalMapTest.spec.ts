import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/common/linealAlgebra/Vector3Dd.js";
import { IndexedColorImageUncompressed } from "vsdk/toolkit/media/image/IndexedColorImageUncompressed.js";
import { NormalMap } from "vsdk/toolkit/media/image/NormalMap.js";

describe("NormalMapTest", () => {
    it.each([
        [1, 1],
        [2, 2],
        [2, 5],
        [5, 2],
    ])("is flat when imported from an image of %d x %d without inner pixels", (width, height) => {
        // 1. Arrange
        const heights = new IndexedColorImageUncompressed();
        heights.init(width, height);
        for (let y = 0; y < height; y++) for (let x = 0; x < width; x++) heights.putPixel(x, y, 10 * x + 10 * y);
        const map = new NormalMap();

        // Action
        const scale = map.importBumpMap(heights, new Vector3Dd(1, 1, 1));

        // Assert
        expect(scale).toEqual(new Vector3Dd(1, 1, 1));
        for (let y = 0; y < height; y++) {
            for (let x = 0; x < width; x++) expect(map.getNormal(x, y)).toEqual(new Vector3Dd(0, 0, 1));
        }
    });

    it("gives the first normal at a tiny negative position", () => {
        // 1. Arrange
        const map = new NormalMap();
        map.init(2, 1);
        map.putNormal(0, 0, new Vector3Dd(1, 0, 0));
        map.putNormal(1, 0, new Vector3Dd(0, 1, 0));

        // Action
        const normal = map.getNormalAt(-1e-18, 0);

        // Assert
        expect(normal.x()).toBeCloseTo(1, 12);
        expect(normal.y()).toBeCloseTo(0, 12);
    });
});
