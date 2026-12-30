import { describe, expect, it } from "vitest";
import type { WorkerExecutionOptions, WorkerExecutor, WorkerTransferValue } from "java/concurrent/WorkerProtocol.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import type { RenderRayStatistics } from "vsdk/toolkit/mathCore/statistics/RenderRayStatistics.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { SimpleBackground } from "vsdk/toolkit/environment/background/SimpleBackground.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import type { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { PointLight } from "vsdk/toolkit/environment/light/PointLight.js";
import { RendererConfiguration } from "vsdk/toolkit/environment/material/RendererConfiguration.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { SimpleScene } from "vsdk/toolkit/environment/scene/SimpleScene.js";
import type { SimpleSceneSnapshot } from "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.js";
import { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";
import {
    ParallelRaytracer,
    type ParallelRaytracerTileRequest,
    type ParallelRaytracerTileResult,
} from "vsdk/toolkit/render/raytracing/ParallelRaytracer.js";
import { ParallelRaytracerTileRenderer } from "vsdk/toolkit/render/raytracing/ParallelRaytracerTileRenderer.js";
import { SimpleRaytracer } from "vsdk/toolkit/render/raytracing/SimpleRaytracer.js";

// TypeScript counterpart of Java's `vsdk.toolkit.render.raytracing.ParallelRaytracerTest`
function createBody(geometry: Geometry, position: Vector3Dd): SimpleBody {
    const body: SimpleBody = new SimpleBody();

    body.setGeometry(geometry);
    body.setPosition(position);
    body.setRotation(new Matrix4x4d());
    body.setRotationInverse(new Matrix4x4d());
    body.setMaterial(new SimpleMaterial().withDiffuse(new ColorRgb(0.8, 0.5, 0.3)));
    return body;
}

function createSnapshot(width: number, height: number): SimpleSceneSnapshot {
    const scene: SimpleScene = new SimpleScene();
    const camera: Camera = new Camera();
    const background: SimpleBackground = new SimpleBackground();

    camera.setPosition(new Vector3Dd(-5, -5, 5));
    camera.setRotation(new Matrix4x4d().eulerAnglesRotation(JavaMath.toRadians(45), JavaMath.toRadians(-35), 0));
    background.setColor(0.2, 0.3, 0.4);
    scene.addCamera(camera);
    scene.addBackground(background);
    scene.addBody(createBody(new Sphere(1.0), new Vector3Dd(0, 0, 0)));
    scene.addBody(createBody(new Box(1, 2, 1), new Vector3Dd(1.5, 0, 0)));
    scene.addLight(new PointLight(new Vector3Dd(3, -3, 4), new ColorRgb(1, 1, 1)));
    return scene.exportToSimpleSceneSnapshot(width, height);
}

/** A worker that runs in this thread: the test does not depend on a platform. */
class InProcessWorker implements WorkerExecutor<ParallelRaytracerTileRequest, ParallelRaytracerTileResult> {
    public terminated = false;
    public bands = 0;
    public descriptors = 0;
    private readonly renderer: ParallelRaytracerTileRenderer = new ParallelRaytracerTileRenderer(
        (_descriptor: WorkerTransferValue, xSize: number, ySize: number) => createSnapshot(xSize, ySize),
    );

    public execute(
        input: ParallelRaytracerTileRequest,
        options?: WorkerExecutionOptions,
    ): Promise<ParallelRaytracerTileResult> {
        this.bands++;
        if (input.sceneDescriptor !== null) {
            this.descriptors++;
        }
        return Promise.resolve(this.renderer.renderTile(input, (value) => options?.onNotice?.(value)));
    }

    public terminate(): void {
        this.terminated = true;
    }
}

describe("ParallelRaytracerTest", () => {
    it("given scene when raytracing in parallel then image equals serial raytracing", async () => {
        // 1. Arrange
        const width = 97;
        const height = 61;
        const quality: RendererConfiguration = new RendererConfiguration();
        const serialImage: RGBImageUncompressed = new RGBImageUncompressed();
        const parallelImage: RGBImageUncompressed = new RGBImageUncompressed();
        const workers: InProcessWorker[] = [];
        const parallelRaytracer: ParallelRaytracer = new ParallelRaytracer(() => {
            const worker: InProcessWorker = new InProcessWorker();
            workers.push(worker);
            return worker;
        }, 4);
        serialImage.init(width, height);
        parallelImage.init(width, height);

        // Action
        new SimpleRaytracer().execute(serialImage, quality, createSnapshot(width, height), null);
        await parallelRaytracer.execute(parallelImage, quality, "test scene", false);
        // Threads are reused between images
        await parallelRaytracer.execute(parallelImage, quality, "test scene", false);
        parallelRaytracer.dispose();

        // Assert
        let differentPixels = 0;
        let objectPixels = 0;
        const backgroundPixel = serialImage.getPixel(0, 0);
        for (let y = 0; y < height; y++) {
            for (let x = 0; x < width; x++) {
                const expected = serialImage.getPixel(x, y);
                const actual = parallelImage.getPixel(x, y);
                if (
                    expected.getR() !== actual.getR() ||
                    expected.getG() !== actual.getG() ||
                    expected.getB() !== actual.getB()
                ) {
                    differentPixels++;
                }
                if (
                    expected.getR() !== backgroundPixel.getR() ||
                    expected.getG() !== backgroundPixel.getG() ||
                    expected.getB() !== backgroundPixel.getB()
                ) {
                    objectPixels++;
                }
            }
        }
        expect(objectPixels).toBeGreaterThan(100);
        expect(differentPixels).toBe(0);
        expect(workers).toHaveLength(4);
        expect(workers.every((worker) => worker.terminated)).toBe(true);
    });

    it("given several bands per worker when raytracing then each worker receives the scene once per image", async () => {
        // 1. Arrange
        const quality: RendererConfiguration = new RendererConfiguration();
        const image: RGBImageUncompressed = new RGBImageUncompressed();
        const workers: InProcessWorker[] = [];
        const parallelRaytracer: ParallelRaytracer = new ParallelRaytracer(() => {
            const worker: InProcessWorker = new InProcessWorker();
            workers.push(worker);
            return worker;
        }, 3);
        image.init(40, 48);

        // Action
        await parallelRaytracer.execute(image, quality, "test scene", false);
        await parallelRaytracer.execute(image, quality, "test scene", false);
        parallelRaytracer.dispose();

        // Assert
        const bands: number = workers.reduce((sum, worker) => sum + worker.bands, 0);
        const descriptors: number = workers.reduce((sum, worker) => sum + worker.descriptors, 0);
        expect(bands).toBeGreaterThan(descriptors);
        // At most one descriptor per worker and image
        expect(descriptors).toBeLessThanOrEqual(2 * workers.length);
        for (const worker of workers) {
            expect(worker.descriptors).toBeLessThanOrEqual(2);
        }
    });

    it("given a new scene version without descriptor when rendering a band then it fails", () => {
        // 1. Arrange
        const renderer: ParallelRaytracerTileRenderer = new ParallelRaytracerTileRenderer(
            (_descriptor: WorkerTransferValue, xSize: number, ySize: number) => createSnapshot(xSize, ySize),
        );
        const request = {
            sceneDescriptor: null,
            sceneVersion: 1,
            reportProgress: false,
            xSize: 8,
            ySize: 8,
            shadingType: new RendererConfiguration().getShadingType(),
            texture: false,
            bumpMap: false,
            meshAccelerationMethod: new RendererConfiguration().getMeshAccelerationMethod(),
            indirectIlluminationModels: new RendererConfiguration().getIndirectIlluminationModels(),
            startX: 0,
            startY: 0,
            width: 8,
            height: 8,
            depthMode: "NONE",
            openGlDepthRangeNear: 0,
            openGlDepthRangeFar: 1,
        } as unknown as ParallelRaytracerTileRequest;

        // Action / Assert
        expect(() => renderer.renderTile(request, () => {})).toThrow();
    });

    it("given default constructor when created then uses one thread per processor", () => {
        // Action
        const raytracer: ParallelRaytracer = new ParallelRaytracer(() => new InProcessWorker());

        // Assert
        expect(raytracer.getNumberOfThreads()).toBe(ParallelRaytracer.availableProcessors());
        expect(raytracer.getNumberOfThreads()).toBe(navigator.hardwareConcurrency);
    });

    it("given scene when raytracing in parallel then ray statistics equal serial", async () => {
        // 1. Arrange
        const width = 97;
        const height = 61;
        const snapshot: SimpleSceneSnapshot = createSnapshot(width, height);
        const quality: RendererConfiguration = new RendererConfiguration();
        const image: RGBImageUncompressed = new RGBImageUncompressed();
        const parallelRaytracer: ParallelRaytracer = new ParallelRaytracer(() => new InProcessWorker(), 4);
        image.init(width, height);

        const serialRaytracer: SimpleRaytracer = new SimpleRaytracer();
        serialRaytracer.execute(image, quality, snapshot, null);

        // Diffuse bodies spawn no secondary rays, so there is one
        // nearest-hit ray per pixel, plus shadow rays from the lit points
        const serial: RenderRayStatistics = serialRaytracer.getRayStatistics();

        // Action
        await parallelRaytracer.execute(image, quality, "test scene", false);
        // Each call reports its own rays, not the sum of the calls
        await parallelRaytracer.execute(image, quality, "test scene", false);
        parallelRaytracer.dispose();

        // Assert
        const parallel: RenderRayStatistics = parallelRaytracer.getRayStatistics();
        expect(serial.getRays()).toBe(width * height);
        expect(serial.getShadowRays()).toBeGreaterThan(0);
        expect(serial.getReflectedRays()).toBe(0);
        expect(serial.getRefractedRays()).toBe(0);
        expect(serial.getTransmittedRays()).toBe(0);
        expect(parallel.getRays()).toBe(serial.getRays());
        expect(parallel.getShadowRays()).toBe(serial.getShadowRays());
        expect(parallel.getReflectedRays()).toBe(serial.getReflectedRays());
        expect(parallel.getRefractedRays()).toBe(serial.getRefractedRays());
        expect(parallel.getTransmittedRays()).toBe(serial.getTransmittedRays());

        // Action
        serialRaytracer.clearRayStatistics();

        // Assert
        expect(serialRaytracer.getRayStatistics().getRays()).toBe(0);
    });
});
