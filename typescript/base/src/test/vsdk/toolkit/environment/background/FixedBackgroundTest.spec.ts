import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { FixedBackground } from "vsdk/toolkit/environment/background/FixedBackground.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { RGBAImageUncompressed } from "vsdk/toolkit/media/image/RGBAImageUncompressed.js";
import { CameraRaySampler } from "vsdk/toolkit/environment/camera/CameraRaySampler.js";

const WIDTH = 60;
const HEIGHT = 40;

// Red and green grow with the column and the row
function gradient(width: number, height: number): RGBAImageUncompressed {
    const image = new RGBAImageUncompressed();

    image.init(width, height);
    for (let y = 0; y < height; y++) {
        for (let x = 0; x < width; x++) {
            image.putPixel(x, y, 4 * x, 4 * y, 255, 255);
        }
    }
    return image;
}

function createCamera(): Camera {
    const camera = new Camera();

    camera.setPosition(new Vector3Dd(3, -2, 1));
    camera.setFov(50);
    camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 4, 2));
    camera.updateViewportResize(WIDTH, HEIGHT);
    return camera;
}

describe("FixedBackgroundTest", () => {
    it("retains its image and camera", () => {
        // 1. Arrange
        const camera = createCamera();
        const image = gradient(1, 1);
        const replacement = gradient(2, 2);
        const background = new FixedBackground(camera, image);

        // Action
        const initial = background.getImage();
        background.setImage(replacement);

        // Assert
        expect(background.getCamera()).toBe(camera);
        expect(initial).toBe(image);
        expect(background.getImage()).toBe(replacement);
    });

    // An image of the size of the viewport is seen pixel by pixel
    it.each([
        [0, 0],
        [59, 0],
        [0, 39],
        [59, 39],
        [30, 20],
        [17, 5],
    ])("gives the pixel (%d, %d) to its projector", (x, y) => {
        // 1. Arrange
        const camera = createCamera();
        const background = new FixedBackground(camera, gradient(WIDTH, HEIGHT));
        const direction = new CameraRaySampler(camera).generateRay(x, y).getDirection().multiply(3);

        // Action
        const color = background.colorInDireccion(direction);

        // Assert
        expect((color.r() * 255) / 4).toBeCloseTo(x, 6);
        expect((color.g() * 255) / 4).toBeCloseTo(y, 6);
        expect(color.b()).toBeCloseTo(1, 9);
    });

    it("stretches a smaller image to the viewport", () => {
        // 1. Arrange
        const camera = createCamera();
        const background = new FixedBackground(camera, gradient(WIDTH / 2, HEIGHT / 4));

        // Action
        const color = background.colorInDireccion(new CameraRaySampler(camera).generateRay(20, 16).getDirection());

        // Assert
        expect((color.r() * 255) / 4).toBeCloseTo(10, 6);
        expect((color.g() * 255) / 4).toBeCloseTo(4, 6);
    });

    it("is black outside the viewport and behind the camera", () => {
        // 1. Arrange
        const camera = createCamera();
        const background = new FixedBackground(camera, gradient(WIDTH, HEIGHT));
        const directions = [
            new CameraRaySampler(camera).generateRay(-2, 20).getDirection(),
            new CameraRaySampler(camera).generateRay(62, 20).getDirection(),
            new CameraRaySampler(camera).generateRay(30, -3).getDirection(),
            new CameraRaySampler(camera).generateRay(30, 42).getDirection(),
            camera.getFront().multiply(-1),
            camera.getLeft(),
        ];

        // Action
        const colors = directions.map((direction) => background.colorInDireccion(direction));

        // Assert
        for (const color of colors) {
            expect([color.r(), color.g(), color.b()]).toEqual([0, 0, 0]);
        }
    });
});
