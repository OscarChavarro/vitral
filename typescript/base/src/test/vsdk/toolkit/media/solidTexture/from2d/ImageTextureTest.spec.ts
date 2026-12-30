import { describe, expect, it } from "vitest";
import { ColorRgba } from "vsdk/toolkit/common/color/ColorRgba.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { RGBAPixelHDR } from "vsdk/toolkit/media/image/RGBAPixelHDR.js";
import { ControlledRGBAImageHDRUncompressed } from "vsdk/toolkit/media/solidTexture/from2d/ControlledRGBAImageHDRUncompressed.js";
import { ImageTexture } from "vsdk/toolkit/media/solidTexture/from2d/ImageTexture.js";
import { ImageToSolidTextureInterpolationTypes } from "vsdk/toolkit/media/solidTexture/from2d/ImageToSolidTextureInterpolationTypes.js";

// Planar maps over the unit square of the plane xy, with an image of 8 x 4
// pixels: the center of the pixel (i, j) is at ((i + 0.5) / 8, (3.5 - j) / 4)
const WIDTH = 8;
const HEIGHT = 4;
const TOLERANCE = 1e-6;

function pixel(r: number, g: number, b: number): RGBAPixelHDR {
    const created = new RGBAPixelHDR();
    created.setR(r);
    created.setG(g);
    created.setB(b);
    return created;
}

/** The levels of the pixel (i, j) are origin + i * stepX + j * stepY */
function createRamp(origin: number[], stepX: number[], stepY: number[]): ControlledRGBAImageHDRUncompressed {
    const image = new ControlledRGBAImageHDRUncompressed();
    const level = (k: number, i: number, j: number): number => origin[k]! + i * stepX[k]! + j * stepY[k]!;
    image.allocate(WIDTH, HEIGHT);
    image.setImageGradient(new Vector3Dd(1, -1, 0));
    for (let j = 0; j < HEIGHT; j++) {
        for (let i = 0; i < WIDTH; i++) image.setPixel(i, j, pixel(level(0, i, j), level(1, i, j), level(2, i, j)));
    }
    return image;
}

function createColorRamps(): ControlledRGBAImageHDRUncompressed {
    return createRamp([0, 0, 51], [20, 0, 0], [0, 40, 0]);
}

/** The position of the interpolated pixel (column, row) */
function atColumn(column: number): number {
    return column / WIDTH;
}

function atRow(row: number): number {
    return (HEIGHT - 1 - row) / HEIGHT;
}

function expectLevels(image: ControlledRGBAImageHDRUncompressed, x: number, y: number, expected: number[]): void {
    const color = new ColorRgba(0, 0, 0, 0);

    new ImageTexture().imageMap(x, y, 0, image, color, TOLERANCE);

    expect(Math.abs(255 * color.getR() - expected[0]!)).toBeLessThan(0.03);
    expect(Math.abs(255 * color.getG() - expected[1]!)).toBeLessThan(0.03);
    expect(Math.abs(255 * color.getB() - expected[2]!)).toBeLessThan(0.03);
}

describe("ImageTextureTest", () => {
    it.each(Object.values(ImageToSolidTextureInterpolationTypes))("keeps a constant image with %s", (type) => {
        // 1. Arrange
        const image = createRamp([100, 150, 200], [0, 0, 0], [0, 0, 0]);
        image.setInterpolationType(type);

        for (let t = 0.03; t < 1; t += 0.11) {
            // Action / Assert
            expectLevels(image, t, 1 - t * t, [100, 150, 200]);
        }
    });

    it.each([
        ImageToSolidTextureInterpolationTypes.NEAREST_NEIGHBOR,
        ImageToSolidTextureInterpolationTypes.BI_LINEAR,
        ImageToSolidTextureInterpolationTypes.CUBIC_SPLINE,
    ])("gives the pixels at their positions with %s", (type) => {
        // 1. Arrange
        const image = createColorRamps();
        image.setInterpolationType(type);

        for (let j = 0; j < HEIGHT; j++) {
            for (let i = 0; i < WIDTH; i++) {
                // Action / Assert
                expectLevels(image, atColumn(i), atRow(j), [20 * i, 40 * j, 51]);
            }
        }
    });

    it.each([
        [3.4, 2.4, 3, 2],
        [3.6, 2.4, 4, 2],
        [3.4, 2.6, 3, 3],
        [2.9, 1.1, 3, 1],
    ])("takes the pixel nearest to (%d, %d)", (column, row, expectedColumn, expectedRow) => {
        // 1. Arrange
        const image = createColorRamps();
        image.setInterpolationType(ImageToSolidTextureInterpolationTypes.NEAREST_NEIGHBOR);

        // Action / Assert
        expectLevels(image, atColumn(column), atRow(row), [20 * expectedColumn, 40 * expectedRow, 51]);
    });

    // A Catmull-Rom spline reproduces linear functions, and at the middle of a
    // step it is halfway
    it("interpolates ramps and steps with a cubic spline", () => {
        // 1. Arrange
        const ramps = createColorRamps();
        const step = createRamp([0, 0, 0], [0, 0, 0], [0, 0, 0]);
        for (let j = 0; j < HEIGHT; j++) for (let i = 4; i < WIDTH; i++) step.setPixel(i, j, pixel(200, 0, 0));
        ramps.setInterpolationType(ImageToSolidTextureInterpolationTypes.CUBIC_SPLINE);
        step.setInterpolationType(ImageToSolidTextureInterpolationTypes.CUBIC_SPLINE);

        // Action / Assert
        expectLevels(ramps, atColumn(3.3), atRow(1.25), [66, 50, 51]);
        expectLevels(step, atColumn(3.5), atRow(1.25), [100, 0, 0]);
        // The spline goes under zero there, and colors are not negative
        expectLevels(step, atColumn(2.5), atRow(1.25), [0, 0, 0]);
    });

    it("takes the red level of a color image as the material", () => {
        // 1. Arrange
        const image = createRamp([0, 0, 0], [0, 0, 0], [0, 0, 0]);
        image.setPixel(3, 2, pixel(31, 99, 99));
        const point = new Vector3Dd(3.5 / WIDTH, 1.5 / HEIGHT, 0);

        // Action
        const material = new ImageTexture().materialMap(point, null, image, 256, TOLERANCE);
        const repeated = new ImageTexture().materialMap(point, null, image, 10, TOLERANCE);

        // Assert
        expect(material).toBe(31);
        expect(repeated).toBe(1);
    });

    // The weights of the luminance are those of Rec. 601: they add up to 1
    it.each([
        [51, 0, 0, 0.299],
        [0, 51, 0, 0.587],
        [0, 0, 51, 0.114],
        [51, 51, 51, 1],
    ])("takes the luminance of steps (%d, %d, %d) as the bump height", (r, g, b, weight) => {
        // 1. Arrange
        const image = createRamp([0, 0, 0], [0, 0, 0], [r, g, b]);
        const normal = new Vector3Dd(0, 1, 0);

        // Action
        const bumped = new ImageTexture().bumpMap(3.5 / WIDTH, 2.5 / HEIGHT, 0, image, 2, normal, TOLERANCE);

        // Assert
        expect(bumped.dotProduct(normal)).toBeCloseTo(Math.cos(Math.atan((2 * weight) / 5)), 9);
    });
});
