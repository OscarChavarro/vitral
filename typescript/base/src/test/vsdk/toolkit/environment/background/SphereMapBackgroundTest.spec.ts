import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { CubeMapBackground } from "vsdk/toolkit/environment/background/CubeMapBackground.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { RGBAImageUncompressed } from "vsdk/toolkit/media/image/RGBAImageUncompressed.js";

function solidImage(r: number, g: number, b: number): RGBAImageUncompressed {
    const image = new RGBAImageUncompressed();
    image.init(2, 2);
    for (let x = 0; x < 2; x++) for (let y = 0; y < 2; y++) image.putPixel(x, y, r, g, b, 255);
    return image;
}

import { SphereMapBackground } from "vsdk/toolkit/environment/background/SphereMapBackground.js";

describe("SphereMapBackgroundTest", () => {
    it("reflects the six faces", () => {
        const camera = new Camera();
        const cube = new CubeMapBackground(
            camera,
            solidImage(255, 0, 0),
            solidImage(0, 255, 0),
            solidImage(0, 0, 255),
            solidImage(255, 255, 0),
            solidImage(255, 0, 255),
            solidImage(0, 255, 255),
        );
        const ball = new SphereMapBackground(camera, SphereMapBackground.createImage(cube, 64));
        for (const axis of [
            new Vector3Dd(0, 1, 0),
            new Vector3Dd(1, 0, 0),
            new Vector3Dd(0, -1, 0),
            new Vector3Dd(-1, 0, 0),
            new Vector3Dd(0, 0, -1),
            new Vector3Dd(0, 0, 1),
        ]) {
            expect(ball.colorInDireccion(axis)).toEqual(cube.colorInDireccion(axis));
        }
    });
});

describe("A sphere map of direction colors", () => {
    const camera = new Camera();
    const images = Array.from({ length: 6 }, (_, side) => {
        const image = new RGBAImageUncompressed();
        image.init(64, 64);
        for (let y = 0; y < 64; y++) {
            for (let x = 0; x < 64; x++) {
                const right = (2 * x) / 63 - 1,
                    up = 1 - (2 * y) / 63;
                const d = [
                    new Vector3Dd(right, 1, up),
                    new Vector3Dd(1, -right, up),
                    new Vector3Dd(-right, -1, up),
                    new Vector3Dd(-1, right, up),
                    new Vector3Dd(right, up, -1),
                    new Vector3Dd(right, -up, 1),
                ][side]!.normalized();
                const toByte = (coordinate: number) => Math.round((coordinate + 1) * 127.5);
                image.putPixel(x, y, toByte(d.x()), toByte(d.y()), toByte(d.z()), 255);
            }
        }
        return image;
    });
    const cube = new CubeMapBackground(camera, images[0]!, images[1]!, images[2]!, images[3]!, images[4]!, images[5]!);
    const image = SphereMapBackground.createImage(cube, 256);
    const ball = new SphereMapBackground(camera, image);

    it("preserves directions across the faces", () => {
        for (let i = 0; i < 36; i++) {
            for (let j = 1; j < 18; j++) {
                const yaw = (i * Math.PI) / 18,
                    pitch = (j * Math.PI) / 18 - Math.PI / 2;
                const d = new Vector3Dd(
                    Math.cos(yaw) * Math.cos(pitch),
                    Math.sin(yaw) * Math.cos(pitch),
                    Math.sin(pitch),
                );
                const color = ball.colorInDireccion(d.multiply(3));
                const seen = new Vector3Dd(2 * color.r() - 1, 2 * color.g() - 1, 2 * color.b() - 1);
                expect(seen.subtract(d).length()).toBeLessThan(d.y() > 0.95 ? 0.35 : 0.06);
            }
        }
    });
    it("keeps the black border out of the front", () => {
        for (const d of [new Vector3Dd(0, 1, 0), new Vector3Dd(1e-9, 1, 0), new Vector3Dd(-1e-3, 1, 1e-3)])
            expect(ball.colorInDireccion(d).g()).toBeGreaterThan(0.95);
    });
    it("shows the back at the center and black at the corners", () => {
        expect(image.getPixel(128, 128).getG() & 255).toBeLessThanOrEqual(1);
        const corner = image.getPixel(0, 0);
        expect([corner.getR(), corner.getG(), corner.getB(), corner.getA() & 255]).toEqual([0, 0, 0, 255]);
    });
    it("returns black for a zero direction", () => {
        expect(ball.colorInDireccion(new Vector3Dd()).r()).toBe(0);
    });
});
