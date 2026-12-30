import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { ControlledRGBAImageHDRUncompressed } from "vsdk/toolkit/media/solidTexture/from2d/ControlledRGBAImageHDRUncompressed.js";
import { ImageToSolidTextureProjectionMethods } from "vsdk/toolkit/media/solidTexture/from2d/ImageToSolidTextureProjectionMethods.js";
import {
    SolidTextureCoordinate,
    SolidTextureCoordinateMapper,
} from "vsdk/toolkit/media/solidTexture/from2d/SolidTextureCoordinateMapper.js";

const WIDTH = 8;
const HEIGHT = 4;
const TOLERANCE = 1e-6;

/** Both ends of each axis are the same place, as the image repeats itself */
function periodicDistance(a: number, b: number, period: number): number {
    const distance = Math.abs(a - b);
    return Math.min(distance, period - distance);
}

function expectMapped(
    image: ControlledRGBAImageHDRUncompressed,
    x: number,
    y: number,
    z: number,
    column: number,
    height: number,
): void {
    const coordinate = new SolidTextureCoordinate(-100, -100);

    const isOutside = new SolidTextureCoordinateMapper().map(x, y, z, image, coordinate, TOLERANCE);

    expect(isOutside).toBe(false);
    expect(periodicDistance(coordinate.getX(), column * WIDTH, WIDTH)).toBeLessThan(3 * TOLERANCE);
    expect(periodicDistance(coordinate.getY(), (1 - height) * HEIGHT, HEIGHT)).toBeLessThan(3 * TOLERANCE);
}

describe("SolidTextureCoordinateMapperTest", () => {
    // Longitude from the x axis towards z, latitude from the south pole
    it.each([
        [1, 0, 0, 0, 0.5],
        [0, 0, 1, 0.25, 0.5],
        [-1, 0, 0, 0.5, 0.5],
        [-1, 1, 0, 0.5, 0.75],
        [-2, 0, -2, 0.625, 0.5],
    ])("maps (%d, %d, %d) on a sphere", (x, y, z, longitude, latitude) => {
        // 1. Arrange
        const image = new ControlledRGBAImageHDRUncompressed();
        image.allocate(WIDTH, HEIGHT);
        image.setMapType(ImageToSolidTextureProjectionMethods.SPHERICAL_MAP);

        // Action / Assert
        expectMapped(image, x, y, z, longitude, latitude);
    });

    // Torus around the y axis with a center circle of radius 2. On that circle
    // the angle around the tube is taken as zero
    it.each([
        [3, 0, 0, 0, 0.5],
        [0, 0, 3, 0.25, 0.5],
        [2, -1, 0, 0, 0.25],
        [2, 0, 0, 0, 0],
        [0, 0, 2, 0.25, 0],
    ])("maps (%d, %d, %d) on a torus", (x, y, z, around, tube) => {
        // 1. Arrange
        const image = new ControlledRGBAImageHDRUncompressed();
        image.allocate(WIDTH, HEIGHT);
        image.setMapType(ImageToSolidTextureProjectionMethods.TORUS_MAP);
        image.setImageGradient(new Vector3Dd(2, 0, 0));

        // Action / Assert
        expectMapped(image, x, y, z, around, tube);
    });
});
