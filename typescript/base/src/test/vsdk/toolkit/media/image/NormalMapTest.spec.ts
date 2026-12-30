import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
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

describe("Repeated heights and color encoding", () => {
    it("uses the opposite edge for both derivatives", () => {
        for (const axis of [0, 1]) {
            const heights = new IndexedColorImageUncompressed();
            heights.init(4, 4);
            for (let i = 0; i < 4; i++) heights.putPixel(axis ? i : 0, axis ? 0 : i, 255);
            const map = new NormalMap();
            map.importBumpMap(heights, new Vector3Dd(6, 6, 1), true);
            for (const [i, slope] of [0, 3, 0, -3].entries()) {
                const normal = map.getNormal(axis ? 0 : i, axis ? i : 0)!;
                expect(axis ? normal.y() : normal.x()).toBeCloseTo(
                    (axis ? -slope : slope) / Math.sqrt(1 + slope * slope),
                    12,
                );
            }
        }
    });
    it("keeps a repeated single pixel flat", () => {
        const heights = new IndexedColorImageUncompressed();
        heights.init(1, 1);
        const map = new NormalMap();
        map.importBumpMap(heights, new Vector3Dd(1, 1, 1), true);
        expect(map.getNormal(0, 0)).toEqual(new Vector3Dd(0, 0, 1));
    });
    // Each component goes from [-1, 1] to [1, 255], and 0 is 128
    it("given normals when exported centered then zero is the middle", () => {
        // 1. Arrange
        const normals = [
            [0, 0, 5],
            [2, 0, 0],
            [-1, 0, 0],
            [0, -3, 0],
            [-1, 0, 1],
        ] as const;
        const map = new NormalMap();
        map.init(5, 1);
        normals.forEach(([x, y, z], i) => map.putNormal(i, 0, new Vector3Dd(x, y, z)));

        // Action
        const image = map.exportToRgbImage(NormalMap.ColorEncoding.CENTERED);

        // Assert
        expect(Array.from(image.getRawImageDirectBuffer())).toEqual(
            [
                [128, 128, 255],
                [255, 128, 128],
                [1, 128, 128],
                [128, 1, 128],
                [38, 128, 217],
            ].flat(),
        );
        expect(map.exportToRgbImage().getRawImageDirectBuffer()[0]).toBe(127);
    });
});
