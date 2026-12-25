// TypeScript counterpart of Java's `vsdk.toolkit.render.raytracing.ParallelRaytracerStressTest`:
// concurrency gate of phase P6 (doc/typeScriptSharedMemoryAllocationPlan.md of
// RenderPark). One prepared snapshot traced by 1, 2, N and 4 N workers (N
// processors) gives the image of the serial raytracer (AE = 0), for the
// triangle meshes of a `RaytracingOfflineExample` scene and for the same
// meshes in a `TriangleMeshGroup`, under BVH and grid acceleration.
//
// The workers are `node:worker_threads` (main step 6 of the plan): the owner
// prepares the snapshot once, with its acceleration structures in shared
// memory (a `SharedArrayAllocator`), and every worker decodes it from the same
// descriptor, reading those structures instead of building its own, as the
// Java threads read the one prepared snapshot; the workers write their bands
// in place into the shared image. The workers can not use the aliases of this
// test runner, so they load the compiled `@vitral/base` and `@vitral/fs`
// (`npm run build` first, as `npm run verify` does).
import { existsSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { describe, expect, it } from "vitest";
import type { WorkerTransferValue } from "@vitral/base/java/concurrent/WorkerProtocol";
import { SharedArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedArrayAllocator";
import { SharedRegion } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedRegion";
import type { Geometry } from "@vitral/base/vsdk/toolkit/environment/geometry/Geometry";
import { TriangleMeshAccelerationMethod } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { TriangleMeshGroup } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup";
import { RendererConfiguration } from "@vitral/base/vsdk/toolkit/environment/material/RendererConfiguration";
import { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { SimpleSceneSnapshot } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleSceneSnapshot";
import { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBImageUncompressed";
import {
    ParallelRaytracer,
    type ParallelRaytracerTileRequest,
    type ParallelRaytracerTileResult,
} from "@vitral/base/vsdk/toolkit/render/raytracing/ParallelRaytracer";
import { SimpleRaytracer } from "@vitral/base/vsdk/toolkit/render/raytracing/SimpleRaytracer";
import { encodeSimpleSceneSnapshot } from "@vitral/base/vsdk/toolkit/render/raytracing/SimpleSceneSnapshotTransfer";
import { NodeWorkerExecutor } from "../../../../../main/java/concurrent/NodeWorkerExecutor.js";
import { ReaderMitScene } from "../../../../../main/vsdk/toolkit/io/geometry/mit/ReaderMitScene.js";
import { VITRAL_REPOSITORY_ROOT } from "../../ReaderTestPaths.js";

const WIDTH = 64;

const HEIGHT = 48;

const baseDist: URL = new URL("../../../../../../../base/dist/", import.meta.url);

const fsDist: URL = new URL("../../../../../../dist/", import.meta.url);

/** Worker entry module: decodes the owner's snapshot and renders its bands */
const workerModule: URL = new URL(
    "data:text/javascript," +
        encodeURIComponent(`
import { installNodeWorkerRuntime } from "${new URL("java/concurrent/NodeWorkerRuntime.js", fsDist).href}";
import { ParallelRaytracerTileRenderer } from "${new URL("vsdk/toolkit/render/raytracing/ParallelRaytracerTileRenderer.js", baseDist).href}";
import { decodeSimpleSceneSnapshot } from "${new URL("vsdk/toolkit/render/raytracing/SimpleSceneSnapshotTransfer.js", baseDist).href}";
const renderer = new ParallelRaytracerTileRenderer((descriptor) => decodeSimpleSceneSnapshot(descriptor));
installNodeWorkerRuntime((request, _signal, notify) => renderer.renderTile(request, notify));
`),
);

function readScene(sceneName: string): SimpleScene {
    const scene: SimpleScene = new SimpleScene();
    const reader: ReaderMitScene = new ReaderMitScene();
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/" + sceneName, scene);
    return scene;
}

/**
The meshes of the scene as one `TriangleMeshGroup` body, placed and shaded as
the first mesh body, with the camera, background and lights of the scene
*/
function groupMeshes(meshScene: SimpleScene): SimpleScene {
    const scene: SimpleScene = new SimpleScene();
    const meshes: TriangleMesh[] = [];
    let firstMeshBody: SimpleBody | null = null;

    for (let i = 0; i < meshScene.getSimpleBodies().size(); i++) {
        const body: SimpleBody = meshScene.getSimpleBodies().get(i);
        const geometry: Geometry | null = body.getGeometry();
        if (geometry instanceof TriangleMesh) {
            meshes.push(geometry);
            if (firstMeshBody === null) {
                firstMeshBody = body;
            }
        }
    }
    const groupBody: SimpleBody = new SimpleBody();
    groupBody.setGeometry(new TriangleMeshGroup(meshes));
    groupBody.setPosition(firstMeshBody!.getPosition());
    groupBody.setRotation(firstMeshBody!.getRotation());
    groupBody.setRotationInverse(firstMeshBody!.getRotationInverse());
    groupBody.setMaterial(firstMeshBody!.getMaterial());
    scene.addBody(groupBody);
    scene.addCamera(meshScene.getActiveCamera());
    scene.addBackground(meshScene.getActiveBackground());
    for (let i = 0; i < meshScene.getLights().size(); i++) {
        scene.addLight(meshScene.getLights().get(i));
    }
    return scene;
}

function countDifferentPixels(expected: RGBImageUncompressed, actual: RGBImageUncompressed): number {
    let differentPixels = 0;
    for (let y = 0; y < HEIGHT; y++) {
        for (let x = 0; x < WIDTH; x++) {
            const a = expected.getPixel(x, y);
            const b = actual.getPixel(x, y);
            if (a.getR() !== b.getR() || a.getG() !== b.getG() || a.getB() !== b.getB()) {
                differentPixels++;
            }
        }
    }
    return differentPixels;
}

function countObjectPixels(image: RGBImageUncompressed): number {
    let objectPixels = 0;
    const backgroundPixel = image.getPixel(0, 0);
    for (let y = 0; y < HEIGHT; y++) {
        for (let x = 0; x < WIDTH; x++) {
            const p = image.getPixel(x, y);
            if (
                p.getR() !== backgroundPixel.getR() ||
                p.getG() !== backgroundPixel.getG() ||
                p.getB() !== backgroundPixel.getB()
            ) {
                objectPixels++;
            }
        }
    }
    return objectPixels;
}

/**
Makes the acceleration structures of the meshes of the snapshot be built in
shared memory (the meshes read by `ReaderMitScene` keep their arrays)
*/
function allocateStructuresInSharedMemory(snapshot: SimpleSceneSnapshot): void {
    const allocator: SharedArrayAllocator = new SharedArrayAllocator(new SharedRegion());
    for (let i = 0; i < snapshot.getSimpleBodies().size(); i++) {
        const geometry: Geometry | null = snapshot.getSimpleBodies().get(i).getGeometry();
        if (geometry instanceof TriangleMesh) {
            geometry.setArrayAllocator(allocator);
        } else if (geometry instanceof TriangleMeshGroup) {
            geometry.setArrayAllocator(allocator);
            for (const mesh of geometry.getMeshes()) {
                mesh.setArrayAllocator(allocator);
            }
        }
    }
}

/**
Traces the prepared snapshot of the scene serially and then with each thread
count (twice per raytracer, as threads are reused between images)
@return the number of pixels that differ from the serial image, summed over
the thread counts; -1 if the serial image shows no object
*/
async function raytraceAtThreadCounts(scene: SimpleScene, method: TriangleMeshAccelerationMethod): Promise<number> {
    const processors: number = ParallelRaytracer.availableProcessors();
    const threadCounts: number[] = [1, 2, processors, 4 * processors];
    const snapshot: SimpleSceneSnapshot = scene.exportToSimpleSceneSnapshot(WIDTH, HEIGHT);
    const quality: RendererConfiguration = new RendererConfiguration();
    const serialImage: RGBImageUncompressed = new RGBImageUncompressed();
    let differentPixels = 0;

    quality.setMeshAccelerationMethod(method);
    allocateStructuresInSharedMemory(snapshot);
    SimpleRaytracer.prepareAccelerationStructures(snapshot.getSimpleBodies(), quality);
    // One descriptor for every image: the workers decode the scene once
    const descriptor: WorkerTransferValue = encodeSimpleSceneSnapshot(snapshot);
    serialImage.init(WIDTH, HEIGHT);
    new SimpleRaytracer().execute(serialImage, quality, snapshot, null);
    if (countObjectPixels(serialImage) <= 100) {
        return -1;
    }
    for (let i = 0; i < threadCounts.length; i++) {
        const parallelRaytracer: ParallelRaytracer = new ParallelRaytracer(
            () => new NodeWorkerExecutor<ParallelRaytracerTileRequest, ParallelRaytracerTileResult>(workerModule),
            threadCounts[i]!,
        );
        for (let pass = 0; pass < 2; pass++) {
            const parallelImage: RGBImageUncompressed = new RGBImageUncompressed();
            parallelImage.init(WIDTH, HEIGHT);
            await parallelRaytracer.execute(parallelImage, quality, descriptor, false);
            differentPixels += countDifferentPixels(serialImage, parallelImage);
        }
        parallelRaytracer.dispose();
    }
    return differentPixels;
}

describe("ParallelRaytracerStressTest", () => {
    // Workers per raytracer up to four per processor, each booting a module graph
    const timeout = 600000;

    it(
        "given_meshScene_when_raytracingWithBvhAtSeveralThreadCounts_then_imagesEqualSerialRaytracing",
        async () => {
            // 1. Arrange
            const scene: SimpleScene = readScene("cow.ray");

            // Action
            const differentPixels: number = await raytraceAtThreadCounts(
                scene,
                TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH,
            );

            // Assert
            expect(
                existsSync(fileURLToPath(new URL("java/concurrent/NodeWorkerRuntime.js", fsDist))),
                "build first",
            ).toBe(true);

            expect(differentPixels).toBe(0);
        },
        timeout,
    );

    it(
        "given_meshScene_when_raytracingWithGridAtSeveralThreadCounts_then_imagesEqualSerialRaytracing",
        async () => {
            // 1. Arrange
            const scene: SimpleScene = readScene("cow.ray");

            // Action
            const differentPixels: number = await raytraceAtThreadCounts(
                scene,
                TriangleMeshAccelerationMethod.VOXEL_GRID,
            );

            // Assert
            expect(
                existsSync(fileURLToPath(new URL("java/concurrent/NodeWorkerRuntime.js", fsDist))),
                "build first",
            ).toBe(true);

            expect(differentPixels).toBe(0);
        },
        timeout,
    );

    it(
        "given_meshGroupScene_when_raytracingWithBvhAtSeveralThreadCounts_then_imagesEqualSerialRaytracing",
        async () => {
            // 1. Arrange
            const scene: SimpleScene = groupMeshes(readScene("cow.ray"));

            // Action
            const differentPixels: number = await raytraceAtThreadCounts(
                scene,
                TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH,
            );

            // Assert
            expect(
                existsSync(fileURLToPath(new URL("java/concurrent/NodeWorkerRuntime.js", fsDist))),
                "build first",
            ).toBe(true);

            expect(differentPixels).toBe(0);
        },
        timeout,
    );

    it(
        "given_meshGroupScene_when_raytracingWithGridAtSeveralThreadCounts_then_imagesEqualSerialRaytracing",
        async () => {
            // 1. Arrange
            const scene: SimpleScene = groupMeshes(readScene("cow.ray"));

            // Action
            const differentPixels: number = await raytraceAtThreadCounts(
                scene,
                TriangleMeshAccelerationMethod.VOXEL_GRID,
            );

            // Assert
            expect(
                existsSync(fileURLToPath(new URL("java/concurrent/NodeWorkerRuntime.js", fsDist))),
                "build first",
            ).toBe(true);

            expect(differentPixels).toBe(0);
        },
        timeout,
    );
});
