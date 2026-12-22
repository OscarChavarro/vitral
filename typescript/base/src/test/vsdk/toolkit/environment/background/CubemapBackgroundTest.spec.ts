import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/common/linealAlgebra/Vector3Dd.js";
import { CubemapBackground } from "vsdk/toolkit/environment/background/CubemapBackground.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { RGBAImageUncompressed } from "vsdk/toolkit/media/image/RGBAImageUncompressed.js";

function solidImage(r: number, g: number, b: number): RGBAImageUncompressed {
    const image = new RGBAImageUncompressed();
    image.init(2, 2);
    for (let x = 0; x < 2; x++) for (let y = 0; y < 2; y++) image.putPixel(x, y, r, g, b, 255);
    return image;
}

describe("CubemapBackgroundTest", () => {
    it("maps each principal direction to its corresponding cube image", () => {
        // 1. Arrange
        const front = solidImage(255, 0, 0);
        const right = solidImage(0, 255, 0);
        const back = solidImage(0, 0, 255);
        const left = solidImage(255, 255, 0);
        const down = solidImage(255, 0, 255);
        const up = solidImage(0, 255, 255);
        const camera = new Camera();
        const background = new CubemapBackground(camera, front, right, back, left, down, up);

        // Action
        const firstColor = background.colorInDireccion(new Vector3Dd(0, 1, 0));
        const secondColor = background.colorInDireccion(new Vector3Dd(0, -1, 0));
        const thirdColor = background.colorInDireccion(new Vector3Dd(1, 0, 0));
        const fourthColor = background.colorInDireccion(new Vector3Dd(-1, 0, 0));
        const fifthColor = background.colorInDireccion(new Vector3Dd(0, 0, 1));
        const sixthColor = background.colorInDireccion(new Vector3Dd(0, 0, -1));

        // Assert
        expect(firstColor).toMatchObject({ rv: 1, gv: 0, bv: 0 });
        expect(secondColor).toMatchObject({ rv: 0, gv: 0, bv: 1 });
        expect(thirdColor).toMatchObject({ rv: 0, gv: 1, bv: 0 });
        expect(fourthColor).toMatchObject({ rv: 1, gv: 1, bv: 0 });
        expect(fifthColor).toMatchObject({ rv: 0, gv: 1, bv: 1 });
        expect(sixthColor).toMatchObject({ rv: 1, gv: 0, bv: 1 });
        expect(background.getImages()).toEqual([front, right, back, left, down, up]);
        expect(background.getCamera()).toBe(camera);
    });

    it("normalizes directions and permits replacing the camera", () => {
        // 1. Arrange
        const image = solidImage(128, 64, 32);
        const background = new CubemapBackground(new Camera(), image, image, image, image, image, image);
        const replacementCamera = new Camera();

        // Action
        const color = background.colorInDireccion(new Vector3Dd(20, 0, 0));
        background.setCamera(replacementCamera);

        // Assert
        expect(color).toMatchObject({
            rv: 128 / 255,
            gv: 64 / 255,
            bv: 32 / 255,
        });
        expect(background.getCamera()).toBe(replacementCamera);
    });
});
