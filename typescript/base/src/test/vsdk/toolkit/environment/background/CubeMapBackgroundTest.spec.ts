import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Vector3Df } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.js";
import { CubeMapBackground } from "vsdk/toolkit/environment/background/CubeMapBackground.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { RGBAImageUncompressed } from "vsdk/toolkit/media/image/RGBAImageUncompressed.js";

function solidImage(r: number, g: number, b: number): RGBAImageUncompressed {
    const image = new RGBAImageUncompressed();
    image.init(2, 2);
    for (let x = 0; x < 2; x++) for (let y = 0; y < 2; y++) image.putPixel(x, y, r, g, b, 255);
    return image;
}

describe("CubeMapBackgroundTest", () => {
    it("maps each principal direction to its corresponding cube image", () => {
        // 1. Arrange
        const front = solidImage(255, 0, 0);
        const right = solidImage(0, 255, 0);
        const back = solidImage(0, 0, 255);
        const left = solidImage(255, 255, 0);
        const down = solidImage(255, 0, 255);
        const up = solidImage(0, 255, 255);
        const camera = new Camera();
        const background = new CubeMapBackground(camera, front, right, back, left, down, up);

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
        const background = new CubeMapBackground(new Camera(), image, image, image, image, image, image);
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

    it("gives black for a missing face and for the zero direction", () => {
        const missing = null as unknown as RGBAImageUncompressed;
        const background = new CubeMapBackground(new Camera(), missing, missing, missing, missing, missing, missing);
        for (const direction of [new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0)]) {
            const color = background.colorInDireccion(direction);
            expect([color.r(), color.g(), color.b()]).toEqual([0, 0, 0]);
        }
    });

    /** Six images of 2 x 2 pixels, whose red is 10*side + 1, 2, 3 and 4 from the top left one */
    function smallImages(): RGBAImageUncompressed[] {
        return Array.from({ length: CubeMapBackground.SIDE_COUNT }, (_, i) => {
            const image = new RGBAImageUncompressed();
            image.init(2, 2);
            for (let j = 0; j < 4; j++) image.putPixel(j % 2, j >> 1, 10 * i + j + 1, 0, 0, 255);
            return image;
        });
    }

    it("does not mix the opposite border at the corners of a sampled side", () => {
        const images = smallImages();
        const background = new CubeMapBackground(
            new Camera(),
            images[0]!,
            images[1]!,
            images[2]!,
            images[3]!,
            images[4]!,
            images[5]!,
        );
        const n = 0.9999;
        // Top left and bottom right of each image, as seen from inside
        const corners = [
            [new Vector3Df(-n, 1, n), new Vector3Df(n, 1, -n)],
            [new Vector3Df(1, n, n), new Vector3Df(1, -n, -n)],
            [new Vector3Df(n, -1, n), new Vector3Df(-n, -1, -n)],
            [new Vector3Df(-1, -n, n), new Vector3Df(-1, n, -n)],
            [new Vector3Df(-n, n, -1), new Vector3Df(n, -n, -1)],
            [new Vector3Df(-n, -n, 1), new Vector3Df(n, n, 1)],
        ] as const;
        for (let i = 0; i < CubeMapBackground.SIDE_COUNT; i++) {
            expect(background.sampleInsideImage(corners[i]![0]).getR(), "side " + i).toBe(10 * i + 1);
            expect(background.sampleInsideImage(corners[i]![1]).getR(), "side " + i).toBe(10 * i + 4);
        }
    });

    it("turns only the sides around when they are faces of the graphics card", () => {
        const images = smallImages();
        const background = new CubeMapBackground(
            new Camera(),
            images[0]!,
            images[1]!,
            images[2]!,
            images[3]!,
            images[4]!,
            null as unknown as RGBAImageUncompressed,
        );
        for (let i = 0; i < CubeMapBackground.UP; i++) {
            const face = background.createCubeMapFace(i)!;
            expect(face.getPixel(0, 0).getR()).toBe(10 * i + (i === CubeMapBackground.DOWN ? 1 : 4));
            expect(face.getPixel(1, 0).getR()).toBe(10 * i + (i === CubeMapBackground.DOWN ? 2 : 3));
        }
        expect(background.createCubeMapFace(CubeMapBackground.UP)).toBeNull();
        expect(background.sampleInsideImage(new Vector3Df(0, 0, 1)).getA()).toBe(0);
    });
});
