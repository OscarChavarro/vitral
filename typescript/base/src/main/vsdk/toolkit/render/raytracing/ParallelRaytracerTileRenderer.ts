import { SharedCounter } from "../../../../java/concurrent/SharedCounter.js";
import type { WorkerTransferValue } from "../../../../java/concurrent/WorkerProtocol.js";
import { IllegalStateException } from "../../../../java/lang/IllegalStateException.js";
import { RaytraceStatistics } from "../../mathCore/statistics/RaytraceStatistics.js";
import { RendererConfiguration } from "../../environment/material/RendererConfiguration.js";
import type { TriangleMeshAccelerationMethod } from "../../environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.js";
import type { SimpleSceneSnapshot } from "../../environment/scene/SimpleSceneSnapshot.js";
import { ProgressMonitor } from "../../gui/feedback/ProgressMonitor.js";
import { RGBImageUncompressed } from "../../media/image/RGBImageUncompressed.js";
import { ZBuffer } from "../../media/image/ZBuffer.js";
import { DepthBufferEncoder } from "./DepthBufferEncoder.js";
import { DepthBufferMode } from "./DepthBufferMode.js";
import type { ParallelRaytracerTileRequest, ParallelRaytracerTileResult } from "./ParallelRaytracer.js";
import {
    decodeParallelRaytracerSharedOutput,
    PARALLEL_RAYTRACER_BAND_FIELDS,
    ParallelRaytracerBandControl,
    type ParallelRaytracerSharedOutput,
} from "./ParallelRaytracerSharedOutput.js";
import { SimpleRaytracer } from "./SimpleRaytracer.js";

/**
Rebuilds, inside a worker, the scene named by a scene descriptor, seen from a
camera exported for an image of the given size.
*/
export type ParallelRaytracerSceneLoader = (
    sceneDescriptor: WorkerTransferValue,
    xSize: number,
    ySize: number,
) => SimpleSceneSnapshot;

/** Forwards every `update` of the raytracer as one progress notice. */
class NotifyingProgressMonitor extends ProgressMonitor {
    public constructor(private readonly notify: (value: WorkerTransferValue) => void) {
        super();
    }
    public begin(): void {}
    public end(): void {}
    public update(_minValue: number, _maxValue: number, _currentValue: number): void {
        this.notify(1);
    }
    public getCurrentPercent(): number {
        return 0;
    }
}

/** Counts every `update` of the raytracer (a row) in the shared progress word */
class SharedRowsProgressMonitor extends ProgressMonitor {
    public constructor(private readonly bandControl: Int32Array) {
        super();
    }
    public begin(): void {}
    public end(): void {}
    public update(_minValue: number, _maxValue: number, _currentValue: number): void {
        Atomics.add(this.bandControl, ParallelRaytracerBandControl.ROWS_DONE, 1);
        Atomics.notify(this.bandControl, ParallelRaytracerBandControl.ROWS_DONE);
    }
    public getCurrentPercent(): number {
        return 0;
    }
}

const NO_BYTES: Uint8Array = new Uint8Array(0);
/** Placeholder of `render`, replaced by `renderTile` with the counters of the request */
const NO_RAY_STATISTICS: Float64Array = new Float64Array(0);

/**
Worker-side half of `ParallelRaytracer`. Java has no counterpart: its
`TileWorker` is a `Callable` on a thread of the same JVM that shares the scene
snapshot and writes straight into the one result image. A worker shares
nothing, so this renders each band into its own copy of the image and returns
just the bytes of that band; the owner splices them into the result. The
pixels are identical either way, because a band only reads the scene and only
writes its own rows.

The scene is rebuilt (through the loader) once per scene version, and reused
for every band of that version: only the first request a worker gets for a
version carries the scene descriptor.

In shared memory mode (a request with `bandControl`), one request renders
many bands: the worker takes them from the shared counter and writes each one
in place into the owner's image and depth buffer, which it rebuilds from the
`sharedOutput` descriptor (objects over the owner's shared memory), counting
the rows done in the shared progress word. Then nothing is copied back.

A worker module installs it with the runtime of its platform, i.e. in Node:
`installNodeWorkerRuntime((request, _signal, notify) => renderer.renderTile(request, notify))`.

Each result carries the rays its request traced (`rayStatistics`, the
counters of the raytracer of this worker, cleared at each request), which the
owner adds to the slot of the worker.
Worker modules should import it by its deep specifier, not the barrel, to keep
their start-up fast.
*/
export class ParallelRaytracerTileRenderer {
    private sceneVersion: number | null = null;
    /// OWN: scene rebuilt from the last descriptor; released when a new one replaces it
    private snapshot: SimpleSceneSnapshot | null = null;
    /// OWN: part of this object; released when the size of the frame changes
    private image: RGBImageUncompressed | null = null;
    /// OWN: part of this object; released when the size of the frame changes
    private depth: ZBuffer | null = null;
    private sharedOutputVersion: number | null = null;
    /// OWN: part of this object; released with it
    private sharedOutput: ParallelRaytracerSharedOutput | null = null;
    private readonly raytracer: SimpleRaytracer = new SimpleRaytracer();

    /**
    @param loadScene rebuilds the scene of a descriptor
    */
    public constructor(private readonly loadScene: ParallelRaytracerSceneLoader) {}

    /**
    Renders one band.
    @param requestRef the band and the scene to render
    @param notify sends a progress notice to the owner
    @return the bytes of the rendered band
    */
    /// BORROW: `requestRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public renderTile(
        requestRef: ParallelRaytracerTileRequest,
        notify: (value: WorkerTransferValue) => void,
    ): ParallelRaytracerTileResult {
        // The counts of this request: the difference of the totals of this realm
        if (requestRef.statistics) {
            RaytraceStatistics.setEnabled(true);
        }
        const before: Float64Array | null = requestRef.statistics ? RaytraceStatistics.exportTotals() : null;
        // The rays of this request alone: the raytracer is kept between requests
        this.raytracer.clearRayStatistics();
        /// OWN: released at the end of this function
        const result: ParallelRaytracerTileResult = this.render(requestRef, notify);
        const rayStatistics: Float64Array = this.raytracer.getRayStatistics().exportCounters();
        if (before === null) {
            return { ...result, rayStatistics };
        }
        const totals: Float64Array = RaytraceStatistics.exportTotals();
        for (let i = 0; i < totals.length; i++) {
            totals[i] = totals[i]! - before[i]!;
        }
        return { ...result, statistics: totals, rayStatistics };
    }

    /// BORROW: `requestRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    private render(
        requestRef: ParallelRaytracerTileRequest,
        notify: (value: WorkerTransferValue) => void,
    ): ParallelRaytracerTileResult {
        if (this.sceneVersion !== requestRef.sceneVersion || this.snapshot === null) {
            if (requestRef.sceneDescriptor === null) {
                throw new IllegalStateException(
                    "The first band of scene version " + requestRef.sceneVersion + " carries no scene descriptor",
                );
            }
            this.snapshot = this.loadScene(requestRef.sceneDescriptor, requestRef.xSize, requestRef.ySize);
            this.sceneVersion = requestRef.sceneVersion;
        }
        /// OWN: released at the end of this function
        const configuration: RendererConfiguration = ParallelRaytracerTileRenderer.configurationOf(requestRef);
        // The snapshot of this worker, prepared before its bands (cpp and Java:
        // `ParallelRaytracer`, once for all the threads)
        SimpleRaytracer.prepareAccelerationStructures(this.snapshot.getSimpleBodies(), configuration);
        this.snapshot.prepare();
        if (requestRef.bandControl !== null) {
            return this.renderSharedBands(requestRef, requestRef.bandControl, configuration, this.snapshot);
        }
        if (
            this.image === null ||
            this.image.getXSize() !== requestRef.xSize ||
            this.image.getYSize() !== requestRef.ySize
        ) {
            this.image = new RGBImageUncompressed();
            this.image.initNoFill(requestRef.xSize, requestRef.ySize);
        }

        /// OWN: released at the end of this function
        let depthEncoder: DepthBufferEncoder | null = null;
        if (requestRef.depthMode !== DepthBufferMode.NONE) {
            depthEncoder = new DepthBufferEncoder(
                requestRef.depthMode as DepthBufferMode,
                this.snapshot.getCameraSnapshot(),
                requestRef.openGlDepthRangeNear,
                requestRef.openGlDepthRangeFar,
            );
            if (
                this.depth === null ||
                this.depth.getXSize() !== requestRef.xSize ||
                this.depth.getYSize() !== requestRef.ySize
            ) {
                this.depth = new ZBuffer(requestRef.xSize, requestRef.ySize);
            }
        }

        this.raytracer.execute(
            this.image,
            configuration,
            this.snapshot,
            requestRef.reportProgress ? new NotifyingProgressMonitor(notify) : null,
            depthEncoder !== null ? this.depth : null,
            depthEncoder,
            requestRef.startX,
            requestRef.startY,
            requestRef.startX + requestRef.width,
            requestRef.startY + requestRef.height,
        );

        // `RGBImageUncompressed` stores row `y` at `(ySize - 1 - y) * rowStride`,
        // so a full-width band is one contiguous byte range. `RasterTileGenerator`
        // in LINEAR mode only ever produces full-width bands, which the owner
        // checks before handing a band over.
        const rowStride: number = requestRef.xSize * 3;
        const raw: Uint8Array = this.image.getRawImageDirectBuffer();
        const start: number = (requestRef.ySize - (requestRef.startY + requestRef.height)) * rowStride;
        const end: number = (requestRef.ySize - requestRef.startY) * rowStride;

        // The depth buffer stores row `y` at `y * xSize`, top row first
        const depth: Float32Array | null =
            depthEncoder !== null && this.depth !== null
                ? this.depth
                      .getZBuffer()
                      .slice(
                          requestRef.startY * requestRef.xSize,
                          (requestRef.startY + requestRef.height) * requestRef.xSize,
                      )
                : null;

        return {
            startY: requestRef.startY,
            height: requestRef.height,
            bytes: raw.slice(start, end),
            depth,
            bandsRendered: 1,
            statistics: null,
            statisticsRealm: RaytraceStatistics.getRealmId(),
            rayStatistics: NO_RAY_STATISTICS,
        };
    }

    /// BORROW: `requestRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    private static configurationOf(requestRef: ParallelRaytracerTileRequest): RendererConfiguration {
        /// OWN: returned to the caller
        const configuration: RendererConfiguration = new RendererConfiguration();
        configuration.setShadingType(requestRef.shadingType);
        configuration.setTexture(requestRef.texture);
        configuration.setBumpMap(requestRef.bumpMap);
        configuration.setMeshAccelerationMethod(requestRef.meshAccelerationMethod as TriangleMeshAccelerationMethod);
        configuration.setIndirectIlluminationModels(requestRef.indirectIlluminationModels);
        return configuration;
    }

    /**
    Shared memory mode: renders bands taken from the shared counter, in place,
    until none is left.
    */
    /// BORROW: `requestRef`, `configurationRef`, `snapshotRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    private renderSharedBands(
        requestRef: ParallelRaytracerTileRequest,
        bandControl: Int32Array,
        configurationRef: RendererConfiguration,
        snapshotRef: SimpleSceneSnapshot,
    ): ParallelRaytracerTileResult {
        if (this.sharedOutputVersion !== requestRef.sharedOutputVersion || this.sharedOutput === null) {
            if (requestRef.sharedOutput === null) {
                throw new IllegalStateException(
                    "The first request of shared output version " +
                        requestRef.sharedOutputVersion +
                        " carries no shared output",
                );
            }
            this.sharedOutput = decodeParallelRaytracerSharedOutput(requestRef.sharedOutput);
            this.sharedOutputVersion = requestRef.sharedOutputVersion;
        }
        /// BORROW: attribute `image`; valid in this function
        const imageRef: RGBImageUncompressed = this.sharedOutput.image;
        /// BORROW: attribute `depth`; valid in this function
        const depthRef: ZBuffer | null = this.sharedOutput.depth;
        const bands: Int32Array | null = requestRef.bands;
        if (bands === null || imageRef.getXSize() !== requestRef.xSize || imageRef.getYSize() !== requestRef.ySize) {
            throw new IllegalStateException("The shared output does not match the request");
        }
        /// OWN: released at the end of this function
        let depthEncoder: DepthBufferEncoder | null = null;
        if (requestRef.depthMode !== DepthBufferMode.NONE && depthRef !== null) {
            depthEncoder = new DepthBufferEncoder(
                requestRef.depthMode as DepthBufferMode,
                snapshotRef.getCameraSnapshot(),
                requestRef.openGlDepthRangeNear,
                requestRef.openGlDepthRangeFar,
            );
        }
        /// OWN: released at the end of this function
        const monitor: ProgressMonitor | null = requestRef.reportProgress
            ? new SharedRowsProgressMonitor(bandControl)
            : null;
        /// OWN: released at the end of this function
        const nextBand: SharedCounter = new SharedCounter(bandControl, ParallelRaytracerBandControl.NEXT_BAND);
        const numberOfBands: number = Math.trunc(bands.length / PARALLEL_RAYTRACER_BAND_FIELDS);
        let rendered = 0;
        let band: number;

        while ((band = nextBand.getAndAdd(1)) < numberOfBands) {
            const field: number = band * PARALLEL_RAYTRACER_BAND_FIELDS;
            const startX: number = bands[field]!;
            const startY: number = bands[field + 1]!;
            this.raytracer.execute(
                imageRef,
                configurationRef,
                snapshotRef,
                monitor,
                depthEncoder !== null ? depthRef : null,
                depthEncoder,
                startX,
                startY,
                startX + bands[field + 2]!,
                startY + bands[field + 3]!,
            );
            rendered++;
        }
        return {
            startY: 0,
            height: 0,
            bytes: NO_BYTES,
            depth: null,
            bandsRendered: rendered,
            statistics: null,
            statisticsRealm: RaytraceStatistics.getRealmId(),
            rayStatistics: NO_RAY_STATISTICS,
        };
    }
}
