import {
  BrowserWorkerExecutor,
  ParallelRaytracer,
  SharedArrayAllocator,
  SharedMemorySupport,
  SharedRegion,
  SimpleRaytracer,
  TriangleMesh,
  TriangleMeshGroup,
  allocateSimpleSceneSnapshotIn,
  encodeSimpleSceneSnapshot,
  type DepthBufferMode,
  type ParallelRaytracerTileRequest,
  type ParallelRaytracerTileResult,
  type RendererConfiguration,
  type RGBImageUncompressed,
  type SimpleSceneSnapshot,
  type WorkerTransferValue,
  type ZBuffer,
} from '@vitral/base';
import type { SceneRaytracingBackend } from '../model/scene';

/**
 * The `SceneRaytracingBackend` of the page: Java's static `ParallelRaytracer`
 * of `Scene`, whose threads are Web Workers here (one per processor, capped as
 * `ShadersExample` caps them: a worker is an OS thread and a module
 * instantiation, too costly to start one per core of a large host). The
 * snapshot travels to the workers encoded with `SimpleSceneSnapshotTransfer`,
 * and `scene-raytracer-tile.worker.ts` rebuilds it.
 *
 * When the page is cross-origin isolated (`run.sh` serves it with COOP/COEP,
 * so `SharedMemorySupport.isAvailable()`), the scene lives in shared memory:
 *   - Before a frame, the meshes, images and volumes of its snapshot move to
 *     the current `SharedRegion`; those already there are reused by
 *     reference (a frame renders a frozen scene: the editor does not change it
 *     while the frame is traced). The acceleration structures are built here,
 *     once, into the same region, and the workers decode a small graph over
 *     it instead of copying the arrays and building the structures again.
 *   - What the editor creates afterwards in those objects (new normals, a
 *     structure for another acceleration method) goes to the same region,
 *     which only grows. When it holds more than twice what the last
 *     compaction left (and at least `COMPACTION_BYTES`), the next frame moves
 *     its scene to a new region and rebuilds its structures there.
 *   - A region is released as a whole when no object keeps a view of it, by
 *     the garbage collector, never per object, and it is not cleared for
 *     reuse: the objects belong to the editable scene, and a body left out
 *     of one frame (hidden) keeps its arrays in the older region.
 * Otherwise (not isolated) every frame copies the snapshot to the workers.
 */
export class WebSceneRaytracingBackend implements SceneRaytracingBackend {
  private static readonly MAX_WORKERS = 8;
  /** A region below this size is not compacted */
  private static readonly COMPACTION_BYTES = 64 * 1024 * 1024;

  private readonly raytracer: ParallelRaytracer;
  private region: SharedRegion | null = null;
  private allocator: SharedArrayAllocator | null = null;
  /** Bytes of the region right after the last compaction */
  private compactedBytes = 0;

  constructor() {
    this.raytracer = new ParallelRaytracer(
      () =>
        new BrowserWorkerExecutor<ParallelRaytracerTileRequest, ParallelRaytracerTileResult>(
          new Worker(new URL('./scene-raytracer-tile.worker', import.meta.url), { type: 'module' }),
        ),
      Math.min(WebSceneRaytracingBackend.MAX_WORKERS, ParallelRaytracer.availableProcessors()),
    );
  }

  async execute(
    image: RGBImageUncompressed,
    depth: ZBuffer | null,
    depthMode: DepthBufferMode,
    quality: RendererConfiguration,
    snapshot: SimpleSceneSnapshot,
    interactiveReport: boolean,
  ): Promise<void> {
    const descriptor: WorkerTransferValue = SharedMemorySupport.isAvailable()
      ? this.shareScene(snapshot, quality)
      : encodeSimpleSceneSnapshot(snapshot);
    await this.raytracer.execute(image, depth, depthMode, quality, descriptor, interactiveReport);
  }

  /** @return bytes of the current shared region (0 when none), to measure memory */
  getSharedBytes(): number {
    return this.region !== null ? this.region.getCommittedBytes() : 0;
  }

  /**
   * Stops the workers.
   */
  dispose(): void {
    this.raytracer.dispose();
  }

  private shareScene(
    snapshot: SimpleSceneSnapshot,
    quality: RendererConfiguration,
  ): WorkerTransferValue {
    if (
      this.region === null ||
      this.region.getUsedBytes() >
        Math.max(2 * this.compactedBytes, WebSceneRaytracingBackend.COMPACTION_BYTES)
    ) {
      this.region = new SharedRegion();
      this.allocator = new SharedArrayAllocator(this.region);
      // The built structures keep the arrays of the older region: build them again
      WebSceneRaytracingBackend.releaseAccelerationStructures(snapshot);
      allocateSimpleSceneSnapshotIn(snapshot, this.allocator);
      SimpleRaytracer.prepareAccelerationStructures(snapshot.getSimpleBodies(), quality);
      this.compactedBytes = this.region.getUsedBytes();
    } else {
      allocateSimpleSceneSnapshotIn(snapshot, this.allocator!);
      SimpleRaytracer.prepareAccelerationStructures(snapshot.getSimpleBodies(), quality);
    }
    try {
      return encodeSimpleSceneSnapshot(snapshot, 64 * 1024);
    } catch (e) {
      // An array given to a setter (kept where it is): copy it to the workers
      console.warn((e instanceof Error ? e.message : String(e)) + '; copying it to each worker');
      return encodeSimpleSceneSnapshot(snapshot);
    }
  }

  private static releaseAccelerationStructures(snapshot: SimpleSceneSnapshot): void {
    const bodies = snapshot.getSimpleBodies();
    for (let i = 0; i < bodies.size(); i++) {
      const geometry = bodies.get(i).getGeometry();
      if (geometry instanceof TriangleMesh) {
        geometry.releaseAccelerationStructure();
      } else if (geometry instanceof TriangleMeshGroup) {
        for (const mesh of geometry.getMeshes()) {
          mesh.releaseAccelerationStructure();
        }
      }
    }
  }
}
