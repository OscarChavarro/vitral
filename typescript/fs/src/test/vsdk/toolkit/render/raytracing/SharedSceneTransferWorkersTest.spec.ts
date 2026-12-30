import { existsSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { Worker } from "node:worker_threads";
import { describe, expect, it } from "vitest";
import { SharedMemorySupport } from "@vitral/base/java/concurrent/SharedMemorySupport";
import type { WorkerTransferValue } from "@vitral/base/java/concurrent/WorkerProtocol";
import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { Matrix4x4d } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { SharedArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedArrayAllocator";
import { SharedRegion } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedRegion";
import { SimpleBackground } from "@vitral/base/vsdk/toolkit/environment/background/SimpleBackground";
import { Camera } from "@vitral/base/vsdk/toolkit/environment/camera/Camera";
import { TriangleMeshAccelerationMethod } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { RendererConfiguration } from "@vitral/base/vsdk/toolkit/environment/material/RendererConfiguration";
import { SimpleMaterial } from "@vitral/base/vsdk/toolkit/environment/material/SimpleMaterial";
import { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { SimpleSceneSnapshot } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleSceneSnapshot";
import { SimpleRaytracer } from "@vitral/base/vsdk/toolkit/render/raytracing/SimpleRaytracer";
import { encodeSimpleSceneSnapshot } from "@vitral/base/vsdk/toolkit/render/raytracing/SimpleSceneSnapshotTransfer";

/*
Main step 5 of the shared memory plan of RenderPark: a scene built with a
`SharedArrayAllocator` and carried by `encodeSimpleSceneSnapshot` is shared by
the workers that decode it, not copied. One worker writes a vertex of the
mesh and another one, which decoded the same descriptor, reads the value it
wrote; so does the owner. (A worker must not write a prepared snapshot; this
one does only to show that the memory is one.) The workers can not use the
aliases of this test runner, so they load the compiled `@vitral/base`
(`npm run build` first, as `npm run verify` does).
*/
const baseDist: URL = new URL("../../../../../../../base/dist/", import.meta.url);

/** Quads along each side of the mesh: 289 vertices and 512 triangles */
const GRID = 16;

/** Strict mode of the transfer: any typed array from 1 KiB must be shared */
const REQUIRE_SHARED_FROM_BYTES = 1024;

const WRITTEN_VALUE = 12345.5;

const workerSource = `
const { workerData, parentPort } = require("node:worker_threads");
(async () => {
    const { decodeSimpleSceneSnapshot } = await import(
        workerData.dist + "vsdk/toolkit/render/raytracing/SimpleSceneSnapshotTransfer.js");
    const { descriptor, flag, role, value } = workerData;
    const snapshot = decodeSimpleSceneSnapshot(descriptor);
    const positions = snapshot.getSimpleBodies().get(0).getGeometry().getVertexPositions();
    if (role === "writer") {
        positions[0] = value;
        Atomics.store(flag, 0, 1);
        Atomics.notify(flag, 0);
    } else if (Atomics.wait(flag, 0, 0, 30000) === "timed-out") {
        throw new Error("the writer did not write");
    }
    parentPort.postMessage(positions[0]);
})().catch((error) => { throw error; });
`;

function runWorker(data: Record<string, unknown>): Promise<number> {
    return new Promise<number>((resolve, reject) => {
        const worker: Worker = new Worker(workerSource, { eval: true, workerData: data });
        worker.once("message", (value: number) => resolve(value));
        worker.once("error", reject);
        worker.once("exit", (code: number) => {
            if (code !== 0) reject(new Error("worker exited with " + code));
        });
    });
}

/** A square of GRID x GRID quads, two triangles each, in the plane z = 0 */
function createGridMesh(allocator: SharedArrayAllocator): TriangleMesh {
    const mesh: TriangleMesh = new TriangleMesh();
    const side: number = GRID + 1;
    mesh.setArrayAllocator(allocator);
    mesh.initVertexPositionsArray(side * side);
    mesh.initTriangleArrays(2 * GRID * GRID);
    const positions: Float64Array = mesh.getVertexPositions()!;
    const indexes: Int32Array = mesh.getTriangleIndexes()!;
    for (let y = 0; y < side; y++) {
        for (let x = 0; x < side; x++) {
            const v: number = 3 * (y * side + x);
            positions[v] = x / GRID - 0.5;
            positions[v + 1] = y / GRID - 0.5;
            positions[v + 2] = 0;
        }
    }
    let t = 0;
    for (let y = 0; y < GRID; y++) {
        for (let x = 0; x < GRID; x++) {
            const a: number = y * side + x;
            indexes.set([a, a + 1, a + side + 1, a, a + side + 1, a + side], t);
            t += 6;
        }
    }
    mesh.calculateNormals();
    return mesh;
}

function createScene(mesh: TriangleMesh): SimpleScene {
    const scene: SimpleScene = new SimpleScene();
    const camera: Camera = new Camera();
    const background: SimpleBackground = new SimpleBackground();
    const body: SimpleBody = new SimpleBody();
    camera.setPosition(new Vector3Dd(0, 0, 3));
    scene.addCamera(camera);
    background.setColor(0.5, 0.5, 0.5);
    scene.addBackground(background);
    body.setGeometry(mesh);
    body.setPosition(new Vector3Dd(0, 0, 0));
    body.setRotation(new Matrix4x4d());
    body.setRotationInverse(new Matrix4x4d());
    body.setMaterial(new SimpleMaterial().withDiffuse(new ColorRgb(0.8, 0.5, 0.3)));
    scene.addBody(body);
    return scene;
}

describe("SharedSceneTransferWorkersTest", () => {
    it("given a scene in shared memory when a worker writes a vertex then another worker and the owner read it", async () => {
        // 1. Arrange
        const region: SharedRegion = new SharedRegion(1 << 20);
        const quality: RendererConfiguration = new RendererConfiguration();

        // Action
        const mesh: TriangleMesh = createGridMesh(new SharedArrayAllocator(region));

        // Assert
        expect(
            existsSync(
                fileURLToPath(new URL("vsdk/toolkit/render/raytracing/SimpleSceneSnapshotTransfer.js", baseDist)),
            ),
            "build @vitral/base first",
        ).toBe(true);

        // Action
        const snapshot: SimpleSceneSnapshot = createScene(mesh).exportToSimpleSceneSnapshot(8, 8);
        quality.setMeshAccelerationMethod(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);
        SimpleRaytracer.prepareAccelerationStructures(snapshot.getSimpleBodies(), quality);
        const descriptor: WorkerTransferValue = encodeSimpleSceneSnapshot(snapshot, REQUIRE_SHARED_FROM_BYTES);
        const flag: Int32Array = SharedMemorySupport.newWords(1);
        const data = { dist: baseDist.href, descriptor, flag, value: WRITTEN_VALUE };

        const [written, read] = await Promise.all([
            runWorker({ ...data, role: "writer" }),
            runWorker({ ...data, role: "reader" }),
        ]);
        const isContained = region.contains(mesh.getVertexPositions()!);

        // Assert
        expect(isContained).toBe(true);
        expect(written).toBe(WRITTEN_VALUE);
        expect(read).toBe(WRITTEN_VALUE);
        expect(mesh.getVertexPositions()![0]).toBe(WRITTEN_VALUE);
    }, 60000);
});
