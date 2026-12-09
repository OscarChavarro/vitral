/*
Deep module specifiers rather than the `@vitral/base` / `@vitral/fs` barrels.
This is a worker entry module: with the barrels, booting one worker per core on
a 72-core host took 19.7 s of module compilation, against 1.3 s through these
specifiers. Every module the worker reaches transitively is written the same
way, for the same reason.
*/
import { installNodeWorkerRuntime } from "@vitral/fs/java/concurrent/NodeWorkerRuntime";
import { ReaderMitScene } from "@vitral/fs/vsdk/toolkit/io/geometry/mit/ReaderMitScene";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { ParallelRaytracerTileRenderer } from "@vitral/base/vsdk/toolkit/render/raytracing/ParallelRaytracerTileRenderer";
import { decodeSimpleSceneSnapshot } from "@vitral/base/vsdk/toolkit/render/raytracing/SimpleSceneSnapshotTransfer";
import type { SimpleSceneSnapshot } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleSceneSnapshot";
import type { WorkerTransferValue } from "@vitral/base/java/concurrent/WorkerProtocol";
import type {
    ParallelRaytracerTileRequest,
    ParallelRaytracerTileResult,
} from "@vitral/base/vsdk/toolkit/render/raytracing/ParallelRaytracer";
// The barrel installs these `RendererConfiguration` methods as a side effect;
// a worker that does not load the barrel must ask for them explicitly.

/**
Worker entry module of the `ParallelRaytracer` used by `RaytracerSimple`.

Java's workers are threads that share the already-parsed scene snapshot. A
Node worker has its own heap. With shared memory, `RaytracerSimple` sends the
encoded snapshot, whose bulk arrays (meshes, images, acceleration structures)
are views of the owner's shared memory: the worker decodes the small rest of
the graph and finds the structures built. Without it, the descriptor is the
scene file name, and each worker reads that file once (the
`ParallelRaytracerTileRenderer` caches it).
*/
function loadScene(sceneDescriptor: WorkerTransferValue, xSize: number, ySize: number): SimpleSceneSnapshot {
    // With shared memory, the owner's snapshot: its arrays are the owner's,
    // and its acceleration structures come built
    if (typeof sceneDescriptor !== "string") {
        return decodeSimpleSceneSnapshot(sceneDescriptor);
    }
    const scene: SimpleScene = new SimpleScene();
    // The file name entry point, as RaytracerSimple: resources resolve from
    // the scene directory.
    new ReaderMitScene().importEnvironment(String(sceneDescriptor), scene);

    const camera = scene.getActiveCamera();
    return scene.exportToSimpleSceneSnapshot(camera.exportToCameraSnapshot(xSize, ySize), scene.getActiveBackground());
}

const renderer: ParallelRaytracerTileRenderer = new ParallelRaytracerTileRenderer(loadScene);

installNodeWorkerRuntime<ParallelRaytracerTileRequest, ParallelRaytracerTileResult>((request, _signal, notify) =>
    renderer.renderTile(request, notify),
);
