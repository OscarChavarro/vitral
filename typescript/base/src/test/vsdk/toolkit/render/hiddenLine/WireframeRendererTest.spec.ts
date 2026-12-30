import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { TriangleMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleMesh.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Calligraphic2DBuffer } from "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.js";
import { WireframeRenderer } from "vsdk/toolkit/render/hiddenLine/WireframeRenderer.js";
import { CameraRaySampler } from "vsdk/toolkit/environment/camera/CameraRaySampler.js";

function createCamera(): Camera {
    const camera = new Camera();

    camera.setPosition(new Vector3Dd(1, -5, 3));
    camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(2, 1, 0));
    camera.updateViewportResize(300, 200);
    return camera;
}

// A triangle whose vertices are in the projectors of three pixels
function createScene(camera: Camera, pixels: [number, number][]): ArrayList<SimpleBody> {
    const mesh = new TriangleMesh();
    const body = new SimpleBody();
    const scene = new ArrayList<SimpleBody>();

    mesh.initVertexPositionsArray(3);
    mesh.initTriangleArrays(1);
    pixels.forEach(([x, y], i) => {
        const ray = new CameraRaySampler(camera).generateRay(x, y);
        const p = ray.getOrigin().add(ray.getDirection().multiply(4 + 5 * i));

        mesh.getVertexPositions()!.set([p.x(), p.y(), p.z()], 3 * i);
        mesh.getTriangleIndexes()![i] = i;
    });
    body.setGeometry(mesh);
    scene.add(body);
    return scene;
}

describe("WireframeRendererTest", () => {
    // The objects used to be projected smaller than they are seen
    it("draws the vertices in their pixels", () => {
        // 1. Arrange
        const pixels: [number, number][] = [
            [40, 60],
            [250, 90],
            [100, 180],
        ];
        const camera = createCamera();
        const scene = createScene(camera, pixels);
        const lines = new Calligraphic2DBuffer();

        // Action
        WireframeRenderer.execute(lines, scene, camera);

        // Assert
        expect(lines.getNumLines()).toBe(3);
        for (let i = 0; i < 3; i++) {
            const ends = [pixels[i]!, pixels[(i + 1) % 3]!];
            ends.forEach(([x, y], k) => {
                // Coordinate in the range [-1, 1] of a pixel, as seen by its projector
                expect(lines.get2DLine(i)![k]!.x()).toBeCloseTo(x / 150 - 1, 6);
                expect(lines.get2DLine(i)![k]!.y()).toBeCloseTo(1 - (y + 1) / 100, 6);
            });
        }
    });

    // Only the visible part is drawn: its ends are in the borders of the viewport
    it("clips the lines to the viewport", () => {
        // 1. Arrange
        const camera = createCamera();
        const scene = createScene(camera, [
            [-60, 60],
            [400, 60],
            [150, -700],
        ]);
        const lines = new Calligraphic2DBuffer();

        // Action
        WireframeRenderer.execute(lines, scene, camera);

        // Assert
        expect(lines.getNumLines()).toBeGreaterThan(0);
        expect(lines.get2DLine(0)![0]!.x()).toBeCloseTo(-1, 4);
        expect(lines.get2DLine(0)![0]!.y()).toBeCloseTo(0.39, 4);
        expect(lines.get2DLine(0)![1]!.x()).toBeCloseTo(1, 4);
        expect(lines.get2DLine(0)![1]!.y()).toBeCloseTo(0.39, 4);
    });
});
